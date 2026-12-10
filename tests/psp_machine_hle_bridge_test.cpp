#include "psp_machine_hle_bridge.hpp"

#include "ben10_hle_modules.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "psprecomp/allegrex_context.hpp"
#include "psprecomp/guest_memory.hpp"
#include "psprecomp/runtime.hpp"

#include <cassert>
#include <cstdint>
#include <cstdio>

using ben10::PspMachineHleBridge;
using ben10::allegrex::Fault;
using ben10::allegrex::PspMachine;

namespace {
constexpr std::uint32_t kCode = 0x08804000u;
constexpr std::uint32_t kData = 0x08805000u;
constexpr std::uint32_t kStub = 0x08804030u;
constexpr std::uint32_t kGeStub = 0x08804038u;

// a0 = kData; *a0 = 7; jal stub; nop; lw v1,4(a0); jal ge_stub; nop; break
const std::uint32_t kProgram[] = {
    0x3C040880u, 0x34845000u, 0x24080007u, 0xAC880000u,
    0x0E20100Cu, 0x00000000u, 0x8C830004u, 0x0E20100Eu,
    0x00000000u, 0x0000000Du, 0x00000000u, 0x00000000u,
    0x00000000u, 0x00000000u, // stub (patched)
    0x00000000u, 0x00000000u, // ge stub (patched)
};

bool load(PspMachine &machine, const std::uint32_t *words, std::size_t bytes) {
    return machine.load_segment(kCode, reinterpret_cast<const std::uint8_t *>(words), bytes, 0x100u) &&
           machine.start(kCode, 0u, 0x09FFF000u);
}
} // namespace

int main() {
    psprecomp::Runtime runtime;
    p3p3ds::KernelState kernel;
    ben10::register_psp_hle_modules(runtime, kernel, nullptr, nullptr, nullptr, nullptr);

    // Test-only import: reads guest memory written by the interpreter, returns
    // through $v0 and writes guest memory the interpreter reads back.
    runtime.register_hle("TestLib", 0x11223344u, [](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
        const std::uint32_t address = ctx.gpr[4];
        ctx.gpr[2] = rt.memory().load32(address) * 6u;
        rt.memory().store32(address + 4u, 0xCAFEu);
    });

    PspMachine machine;
    assert(load(machine, kProgram, sizeof(kProgram)));
    PspMachineHleBridge bridge(machine, runtime);
    assert(bridge.bind_import_stub(kStub, "TestLib", 0x11223344u) == 0u); // needs attach
    assert(bridge.attach());
    assert(runtime.memory().load32(kCode) == kProgram[0]); // loaded image mirrored

    const char manifest[] =
        "B10I 1\n"
        "# stub library nid\n"
        "0x08804030 TestLib 0x11223344\n"
        "08804038 sceGe_user E47E40E4\n";
    assert(bridge.bind_import_manifest(manifest) == 2u);
    assert(runtime.memory().load32(kStub) == 0x03E00008u);
    const std::uint32_t stub_syscall = runtime.memory().load32(kStub + 4u);
    assert((stub_syscall & 0xFC00003Fu) == 0x0000000Cu);
    const auto *binding = bridge.binding_for_code(stub_syscall >> 6u);
    assert(binding && binding->library == "TestLib" && binding->nid == 0x11223344u);
    // Aliased stubs must not allocate different syscall identities.
    assert(bridge.bind_import_stub(kStub | 0x40000000u, "TestLib", 0x11223344u) == (stub_syscall >> 6u));
    assert(runtime.memory().load32(kStub + 4u) == stub_syscall);

    assert(machine.run(64) == Fault::Breakpoint);
    assert(machine.cpu().fault_pc == kCode + 0x24u);
    assert(bridge.stats().dispatched == 2u);
    assert(machine.cpu().gpr[3] == 0xCAFEu);                 // HLE store visible to CPU
    assert(machine.cpu().gpr[2] == kernel.ge().edram_base()); // real P3P3DS module
    assert(machine.cpu().gpr[0] == 0u);
    assert(runtime.memory().load32(kData) == 7u);            // CPU store visible to HLE

    // Alias access goes through the same memory that HLE modules use.
    std::uint32_t aliased = 0;
    assert(machine.bus().read32(machine.bus().user, kData | 0x40000000u, &aliased) && aliased == 7u);
    assert(machine.bus().write32(machine.bus().user, kData | 0xC0000000u, 0x11223344u));
    assert(runtime.memory().load32(kData) == 0x11223344u);
    assert(!machine.bus().write32(machine.bus().user, kData + 1u, 0xFFFFFFFFu));
    assert(!machine.bus().read32(machine.bus().user, kData + 1u, &aliased));
    assert(runtime.memory().load32(kData) == 0x11223344u);

    // Scratchpad stays on PspMemory and is still reachable through the bus.
    std::uint32_t scratch = 0;
    assert(machine.bus().write32(machine.bus().user, 0x00010000u, 0x5C5Cu));
    assert(machine.bus().read32(machine.bus().user, 0x00010000u, &scratch) && scratch == 0x5C5Cu);

    assert(machine.bus().write32(machine.bus().user, 0x40010000u, 0xCAFEu));
    assert(machine.bus().read32(machine.bus().user, 0xC0010000u, &scratch) && scratch == 0xCAFEu);

    // Unbound syscall codes fault with diagnostics instead of being ignored.
    PspMachine unbound_machine;
    const std::uint32_t unbound[] = {0x0000000Cu | (0x999u << 6u), 0x00000000u};
    assert(load(unbound_machine, unbound, sizeof(unbound)));
    psprecomp::Runtime unbound_runtime;
    PspMachineHleBridge unbound_bridge(unbound_machine, unbound_runtime);
    assert(unbound_bridge.attach());
    assert(unbound_machine.run(4) == Fault::Syscall);
    assert(unbound_bridge.stats().unbound_traps == 1u);
    assert(unbound_bridge.stats().last_unbound_code == 0x999u);

    assert(unbound_bridge.bind_import_manifest("nope\n") == 0u);
    assert(!unbound_bridge.last_error().empty());

    std::puts("psp_machine_hle_bridge_test: ok");
    return 0;
}
