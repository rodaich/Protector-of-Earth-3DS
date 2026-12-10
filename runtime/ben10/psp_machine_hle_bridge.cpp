#include "psp_machine_hle_bridge.hpp"

#include "psprecomp/allegrex_context.hpp"
#include "psprecomp/guest_memory.hpp"
#include "psprecomp/runtime.hpp"

#include <charconv>
#include <exception>
#include <span>

namespace ben10 {
namespace {

constexpr std::uint32_t kJrRa = 0x03E00008u;
constexpr std::uint32_t kMaxSyscallCode = 0xFFFFFu;

bool is_scratchpad(std::uint32_t address) {
    const std::uint32_t physical = allegrex::PspMemory::normalize_address(address);
    return physical >= allegrex::PspMemory::kScratchBase &&
           physical < allegrex::PspMemory::kScratchBase + allegrex::PspMemory::kScratchSize;
}

PspMachineHleBridge *self(void *user) { return static_cast<PspMachineHleBridge *>(user); }

bool parse_hex(std::string_view text, std::uint32_t &value) {
    if (text.size() > 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) text.remove_prefix(2);
    if (text.empty()) return false;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value, 16);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
}

std::string_view next_token(std::string_view &line) {
    const auto start = line.find_first_not_of(" \t\r");
    if (start == std::string_view::npos) { line = {}; return {}; }
    line.remove_prefix(start);
    const auto end = line.find_first_of(" \t\r");
    const std::string_view token = line.substr(0, end);
    line = end == std::string_view::npos ? std::string_view{} : line.substr(end);
    return token;
}

} // namespace

// Each accessor needs the bridge (for the runtime) and, for scratchpad, the
// original PspMemory bus; both live on the bridge, which owns no other state.
class BridgeMemoryAccess {
public:
    template <typename T, typename Load>
    static bool read(void *user, std::uint32_t address, T *out, Load load,
                     bool (*scratch)(void *, std::uint32_t, T *)) {
        if (!user || !out || (address & (sizeof(T) - 1u)) != 0u) return false;
        auto *bridge = self(user);
        address = allegrex::PspMemory::normalize_address(address);
        if (is_scratchpad(address)) return scratch && scratch(bridge->scratch_bus_.user, address, out);
        try {
            *out = static_cast<T>(load(bridge->runtime_.memory(), address));
            return true;
        } catch (const std::exception &) {
            return false;
        }
    }
    template <typename T, typename Store>
    static bool write(void *user, std::uint32_t address, T value, Store store,
                      bool (*scratch)(void *, std::uint32_t, T)) {
        if (!user || (address & (sizeof(T) - 1u)) != 0u) return false;
        auto *bridge = self(user);
        address = allegrex::PspMemory::normalize_address(address);
        if (is_scratchpad(address)) return scratch && scratch(bridge->scratch_bus_.user, address, value);
        try {
            store(bridge->runtime_.memory(), address, value);
            return true;
        } catch (const std::exception &) {
            return false;
        }
    }
};

PspMachineHleBridge::PspMachineHleBridge(allegrex::PspMachine &machine, psprecomp::Runtime &runtime)
    : machine_(machine), runtime_(runtime) {}

bool PspMachineHleBridge::attach() {
    if (attached_) return true;
    try {
        const auto *ram = machine_.memory().ram_data();
        runtime_.memory().copy_in(allegrex::PspMemory::kRamBase,
                                  std::span<const std::uint8_t>(ram, allegrex::PspMemory::kRamSize));
    } catch (const std::exception &error) {
        fail(std::string("failed to mirror PSP RAM into GuestMemory: ") + error.what());
        return false;
    }

    scratch_bus_ = allegrex::PspMemory::make_bus(machine_.memory());
    allegrex::Bus &bus = machine_.bus();
    bus.user = this;
    bus.read8 = &PspMachineHleBridge::bus_read8;
    bus.read16 = &PspMachineHleBridge::bus_read16;
    bus.read32 = &PspMachineHleBridge::bus_read32;
    bus.write8 = &PspMachineHleBridge::bus_write8;
    bus.write16 = &PspMachineHleBridge::bus_write16;
    bus.write32 = &PspMachineHleBridge::bus_write32;
    machine_.set_syscall_handler(&PspMachineHleBridge::on_syscall, this);

    auto &ctx = runtime_.cpu();
    const auto &cpu = machine_.cpu();
    for (std::size_t i = 0; i < 32; ++i) ctx.gpr[i] = cpu.gpr[i];
    ctx.hi = cpu.hi;
    ctx.lo = cpu.lo;
    ctx.pc = cpu.pc;
    attached_ = true;
    return true;
}

std::uint32_t PspMachineHleBridge::bind_import_stub(std::uint32_t stub_address, std::string_view library,
                                                    std::uint32_t nid) {
    if (!attached_) { fail("bind_import_stub requires attach()"); return 0; }
    if ((stub_address & 3u) != 0u) { fail("import stub address is not word aligned"); return 0; }
    if (library.empty()) { fail("import stub has no library name"); return 0; }
    stub_address = allegrex::PspMemory::normalize_address(stub_address);
    // Validate both instruction words before writing either one.
    if (!runtime_.memory().contains(stub_address, 8u)) {
        fail("import stub crosses unmapped guest memory"); return 0;
    }

    std::uint32_t code = 0;
    if (const auto existing = code_by_stub_.find(stub_address); existing != code_by_stub_.end()) {
        code = existing->second;
    } else {
        if (next_code_ > kMaxSyscallCode) { fail("syscall code space exhausted"); return 0; }
        code = next_code_++;
    }

    try {
        runtime_.memory().store32(stub_address, kJrRa);
        runtime_.memory().store32(stub_address + 4u, 0x0000000Cu | (code << 6u));
    } catch (const std::exception &error) {
        fail(std::string("cannot patch import stub: ") + error.what());
        return 0;
    }
    bindings_[code] = Binding{stub_address, std::string(library), nid};
    code_by_stub_[stub_address] = code;
    return code;
}

std::size_t PspMachineHleBridge::bind_import_manifest(std::string_view text) {
    std::size_t bound = 0;
    bool header_seen = false;
    std::size_t line_number = 0;
    while (!text.empty()) {
        const auto newline = text.find('\n');
        std::string_view line = text.substr(0, newline);
        text = newline == std::string_view::npos ? std::string_view{} : text.substr(newline + 1);
        ++line_number;
        if (const auto comment = line.find('#'); comment != std::string_view::npos) line = line.substr(0, comment);

        const std::string_view first = next_token(line);
        if (first.empty()) continue;
        if (!header_seen) {
            if (first != "B10I" || next_token(line) != "1") {
                fail("import manifest is missing the 'B10I 1' header");
                return bound;
            }
            header_seen = true;
            continue;
        }
        const std::string_view library = next_token(line);
        const std::string_view nid_text = next_token(line);
        std::uint32_t stub = 0, nid = 0;
        if (library.empty() || !parse_hex(first, stub) || !parse_hex(nid_text, nid) || !next_token(line).empty()) {
            fail("malformed import manifest line " + std::to_string(line_number));
            return bound;
        }
        if (bind_import_stub(stub, library, nid) == 0) return bound;
        ++bound;
    }
    if (!header_seen) fail("import manifest is empty");
    return bound;
}

const PspMachineHleBridge::Binding *PspMachineHleBridge::binding_for_code(std::uint32_t code) const {
    const auto it = bindings_.find(code);
    return it == bindings_.end() ? nullptr : &it->second;
}

bool PspMachineHleBridge::on_syscall(void *user, allegrex::Cpu *cpu, std::uint32_t code) {
    return cpu != nullptr && self(user)->dispatch(*cpu, code);
}

bool PspMachineHleBridge::dispatch(allegrex::Cpu &cpu, std::uint32_t code) {
    const auto it = bindings_.find(code);
    if (it == bindings_.end()) {
        ++stats_.unbound_traps;
        stats_.last_unbound_code = code;
        return false;
    }
    if (runtime_.stopped()) {
        ++stats_.hle_failures;
        fail("HLE runtime is stopped");
        return false;
    }

    // The runtime context persists between calls so FPU/VFPU state owned by
    // HLE modules survives; only the interpreter-owned integer state is synced.
    auto &ctx = runtime_.cpu();
    for (std::size_t i = 0; i < 32; ++i) ctx.gpr[i] = cpu.gpr[i];
    ctx.hi = cpu.hi;
    ctx.lo = cpu.lo;
    ctx.pc = cpu.pc;

    try {
        runtime_.invoke_import(it->second.library, it->second.nid, ctx);
    } catch (const std::exception &error) {
        ++stats_.hle_failures;
        fail(it->second.library + " HLE threw: " + error.what());
        return false;
    }
    if (runtime_.stopped()) {
        ++stats_.hle_failures;
        fail("HLE stopped the runtime in " + it->second.library);
        return false;
    }

    for (std::size_t i = 1; i < 32; ++i) cpu.gpr[i] = ctx.gpr[i];
    cpu.gpr[0] = 0;
    cpu.hi = ctx.hi;
    cpu.lo = ctx.lo;
    ++stats_.dispatched;
    return true;
}

void PspMachineHleBridge::fail(std::string message) { last_error_ = std::move(message); }

bool PspMachineHleBridge::bus_read8(void *user, std::uint32_t address, std::uint8_t *out) {
    return BridgeMemoryAccess::read(user, address, out,
        [](psprecomp::GuestMemory &m, std::uint32_t a) { return m.load8(a); }, self(user)->scratch_bus_.read8);
}
bool PspMachineHleBridge::bus_read16(void *user, std::uint32_t address, std::uint16_t *out) {
    return BridgeMemoryAccess::read(user, address, out,
        [](psprecomp::GuestMemory &m, std::uint32_t a) { return m.load16(a); }, self(user)->scratch_bus_.read16);
}
bool PspMachineHleBridge::bus_read32(void *user, std::uint32_t address, std::uint32_t *out) {
    return BridgeMemoryAccess::read(user, address, out,
        [](psprecomp::GuestMemory &m, std::uint32_t a) { return m.load32(a); }, self(user)->scratch_bus_.read32);
}
bool PspMachineHleBridge::bus_write8(void *user, std::uint32_t address, std::uint8_t value) {
    return BridgeMemoryAccess::write(user, address, value,
        [](psprecomp::GuestMemory &m, std::uint32_t a, std::uint8_t v) { m.store8(a, v); }, self(user)->scratch_bus_.write8);
}
bool PspMachineHleBridge::bus_write16(void *user, std::uint32_t address, std::uint16_t value) {
    return BridgeMemoryAccess::write(user, address, value,
        [](psprecomp::GuestMemory &m, std::uint32_t a, std::uint16_t v) { m.store16(a, v); }, self(user)->scratch_bus_.write16);
}
bool PspMachineHleBridge::bus_write32(void *user, std::uint32_t address, std::uint32_t value) {
    return BridgeMemoryAccess::write(user, address, value,
        [](psprecomp::GuestMemory &m, std::uint32_t a, std::uint32_t v) { m.store32(a, v); }, self(user)->scratch_bus_.write32);
}

} // namespace ben10
