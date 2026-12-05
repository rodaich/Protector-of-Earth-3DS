#pragma once

#include "psp_machine.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace psprecomp {
class Runtime;
}

namespace ben10 {

// Connects the portable Allegrex interpreter (PspMachine) to the PSPRecomp /
// P3P3DS HLE registry.
//
// Memory: after attach(), PSPRecomp's GuestMemory is the single source of
// truth for RAM and VRAM. The loaded PT_LOAD images are copied into it once
// and the interpreter bus is rerouted to it, so the CPU and every HLE module
// see the same bytes. Scratchpad stays in PspMemory because GuestMemory does
// not model it.
//
// Imports: each bound import stub is rewritten to `jr $ra; syscall <code>`
// with a bridge-assigned code, exactly as the PSP kernel does at module load.
// When the CPU traps on that syscall the bridge copies registers into the
// runtime context, dispatches Runtime::invoke_import(library, nid) and copies
// the results back.
class PspMachineHleBridge {
public:
    static constexpr std::uint32_t kFirstSyscallCode = 0x1000u;

    struct Binding {
        std::uint32_t stub_address = 0;
        std::string library;
        std::uint32_t nid = 0;
    };

    struct Stats {
        std::uint64_t dispatched = 0;
        std::uint64_t unbound_traps = 0;
        std::uint64_t hle_failures = 0;
        std::uint32_t last_unbound_code = 0;
    };

    PspMachineHleBridge(allegrex::PspMachine &machine, psprecomp::Runtime &runtime);
    PspMachineHleBridge(const PspMachineHleBridge &) = delete;
    PspMachineHleBridge &operator=(const PspMachineHleBridge &) = delete;

    // Call after load_module*/start. Copies loaded RAM into GuestMemory and
    // installs the bus and syscall hooks. Idempotent.
    bool attach();
    [[nodiscard]] bool attached() const noexcept { return attached_; }

    // Bind one function import stub. Returns the assigned syscall code, or 0
    // on failure (see last_error()). Requires attach().
    std::uint32_t bind_import_stub(std::uint32_t stub_address, std::string_view library,
                                   std::uint32_t nid);

    // Text manifest produced by tools/pack_psp_imports.py:
    //   B10I 1
    //   <stub_address_hex> <library> <nid_hex>
    // Returns the number of stubs bound; stops on the first malformed line.
    std::size_t bind_import_manifest(std::string_view manifest_text);

    [[nodiscard]] const Binding *binding_for_code(std::uint32_t code) const;
    [[nodiscard]] const Stats &stats() const noexcept { return stats_; }
    [[nodiscard]] const std::string &last_error() const noexcept { return last_error_; }

private:
    friend class BridgeMemoryAccess;
    static bool on_syscall(void *user, allegrex::Cpu *cpu, std::uint32_t code);
    static bool bus_read8(void *, std::uint32_t, std::uint8_t *);
    static bool bus_read16(void *, std::uint32_t, std::uint16_t *);
    static bool bus_read32(void *, std::uint32_t, std::uint32_t *);
    static bool bus_write8(void *, std::uint32_t, std::uint8_t);
    static bool bus_write16(void *, std::uint32_t, std::uint16_t);
    static bool bus_write32(void *, std::uint32_t, std::uint32_t);

    bool dispatch(allegrex::Cpu &cpu, std::uint32_t code);
    void fail(std::string message);

    allegrex::PspMachine &machine_;
    psprecomp::Runtime &runtime_;
    allegrex::Bus scratch_bus_{};
    std::unordered_map<std::uint32_t, Binding> bindings_;
    std::unordered_map<std::uint32_t, std::uint32_t> code_by_stub_;
    std::uint32_t next_code_ = kFirstSyscallCode;
    Stats stats_{};
    std::string last_error_;
    bool attached_ = false;
};

} // namespace ben10
