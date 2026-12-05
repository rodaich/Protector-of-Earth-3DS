#include "psp_machine.hpp"

#include <cassert>
#include <cstdint>

using namespace ben10::allegrex;

static bool test_syscall(void *user, Cpu *cpu, std::uint32_t code) {
    auto *calls = static_cast<unsigned *>(user);
    if (code != 0x12345u || !cpu || !calls) return false;
    ++*calls;
    cpu->gpr[2] = 0xB10u;
    return true;
}

int main() {
    PspMachine machine;
    // addiu r2,r0,42 ; addiu r3,r2,1 ; sw r3,0(r4) ; loop: j loop ; nop
    const std::uint32_t words[] = {
        0x2402002Au, 0x24430001u, 0xAC830000u, 0x0A201003u, 0x00000000u
    };
    const auto *bytes = reinterpret_cast<const std::uint8_t *>(words);
    assert(machine.load_segment(0x08804000u, bytes, sizeof(words), sizeof(words) + 16,
                                PspMachine::kSegmentExecutable));
    const std::uint32_t data_word = 0x12345678u;
    const auto *data_bytes = reinterpret_cast<const std::uint8_t *>(&data_word);
    assert(machine.load_segment(0x08805000u, data_bytes, sizeof(data_word),
                                sizeof(data_word), 0u));
    assert(!machine.start(0x08805000u)); // mapped data is not executable
    assert(!machine.load_segment(0x08804004u, bytes, sizeof(words) - 4,
                                 sizeof(words) - 4)); // overlapping PT_LOAD rejected
    assert(!machine.load_segment(0x88804000u, bytes, sizeof(words), sizeof(words),
                                PspMachine::kSegmentExecutable)); // KSEG0 alias overlap
    std::uint32_t bss = 1;
    assert(machine.memory().read32(0x08804014u, bss) && bss == 0u);
    assert(machine.start(0x08804000u));
    assert(machine.cpu().gpr[28] == 0u && machine.cpu().gpr[29] == 0u);
    machine.cpu().gpr[4] = 0x08804100u;
    assert(machine.run(3) == Fault::None);
    std::uint32_t stored = 0;
    assert(machine.memory().read32(0x08804100u, stored) && stored == 43u);
    assert(machine.cpu().gpr[2] == 42u && machine.cpu().gpr[3] == 43u);
    assert(machine.run(10) == Fault::None); // loop remains within budget

    // A handled syscall advances past the instruction and updates guest state.
    PspMachine syscall_machine;
    const std::uint32_t syscall_word = (0x12345u << 6) | 0x0Cu;
    assert(syscall_machine.load_segment(0x08806000u,
        reinterpret_cast<const std::uint8_t *>(&syscall_word), 4, 4));
    assert(syscall_machine.start(0x08806000u));
    unsigned syscall_count = 0;
    syscall_machine.set_syscall_handler(&test_syscall, &syscall_count);
    assert(syscall_machine.step() == Fault::None);
    assert(syscall_count == 1u && syscall_machine.cpu().gpr[2] == 0xB10u);
    assert(syscall_machine.cpu().pc == 0x08806004u);

    // Exact syscall registrations are deterministic and reject ambiguous IDs.
    PspMachine registry_machine;
    assert(registry_machine.load_segment(0x08806800u,
        reinterpret_cast<const std::uint8_t *>(&syscall_word), 4, 4));
    assert(registry_machine.start(0x08806800u));
    unsigned registered_count = 0;
    assert(registry_machine.register_syscall(0x12345u, &test_syscall,
                                              &registered_count));
    assert(!registry_machine.register_syscall(0x12345u, &test_syscall,
                                               &registered_count));
    assert(!registry_machine.register_syscall(0x100000u, &test_syscall,
                                               &registered_count));
    assert(!registry_machine.register_syscall(0x12346u, nullptr,
                                               &registered_count));
    assert(registry_machine.step() == Fault::None);
    assert(registered_count == 1u && registry_machine.cpu().gpr[2] == 0xB10u);
    assert(registry_machine.unregister_syscall(0x12345u));
    assert(!registry_machine.unregister_syscall(0x12345u));
    registry_machine.cpu().pc = 0x08806800u;
    assert(registry_machine.step() == Fault::Syscall);

    // An unhandled syscall remains a visible guest trap.
    PspMachine unhandled_machine;
    assert(unhandled_machine.load_segment(0x08807000u,
        reinterpret_cast<const std::uint8_t *>(&syscall_word), 4, 4));
    assert(unhandled_machine.start(0x08807000u));
    assert(unhandled_machine.step() == Fault::Syscall);
    assert(unhandled_machine.cpu().fault_pc == 0x08807000u);
    // Explicit PSP startup context initializes $gp/$sp and validates alignment.
    PspMachine context_machine;
    assert(context_machine.load_segment(0x08808000u, bytes, sizeof(words), sizeof(words)));
    assert(context_machine.load_segment(0x08809000u, data_bytes, sizeof(data_word), sizeof(data_word), 0u));
    assert(!context_machine.start(0x08808000u, 0x04000010u, 0x08810000u)); // GP cannot point to VRAM
    assert(!context_machine.start(0x08808000u, 0x0A000000u, 0x08810000u));
    assert(!context_machine.start(0x08808000u, 0x08809000u, 0x08810004u));
    // A stack top exactly at RAM end is valid: its preceding bytes are mapped.
    assert(context_machine.start(0x08808000u, 0x08809000u, 0x0A000000u));
    assert(context_machine.cpu().gpr[29] == 0x0A000000u);
    // But a stack top beyond RAM cannot provide the required mapped frame.
    assert(!context_machine.start(0x08808000u, 0x08809000u, 0x0A000008u));
    assert(context_machine.start(0x08808000u, 0x08809000u, 0x08810000u));
    assert(context_machine.cpu().gpr[28] == 0x08809000u);
    assert(context_machine.cpu().gpr[29] == 0x08810000u);

    // The guest may enter the same loaded code through its KSEG0 alias.
    PspMachine alias_machine;
    assert(alias_machine.load_segment(0x0880A000u, bytes, sizeof(words), sizeof(words)));
    assert(alias_machine.start(0x8880A000u));
    assert(alias_machine.cpu().pc == 0x8880A000u);
    assert(alias_machine.step() == Fault::None);

    // Batch module handoff: all PT_LOAD ranges, entry, GP and SP are validated
    // before the machine mutates guest memory.
    PspMachine module_machine;
    const PspMachine::SegmentImage module_segments[] = {
        {0x0880B000u, bytes, sizeof(words), sizeof(words) + 16,
         PspMachine::kSegmentExecutable},
        {0x0880C000u, data_bytes, sizeof(data_word), sizeof(data_word), 0u},
    };
    assert(module_machine.load_module(module_segments, 2, 0x0880B000u,
                                      0x0880C000u, 0x0880D000u));
    assert(module_machine.cpu().pc == 0x0880B000u);
    assert(module_machine.cpu().gpr[28] == 0x0880C000u);
    assert(module_machine.cpu().gpr[29] == 0x0880D000u);
    assert(module_machine.memory().read32(0x0880B014u, bss) && bss == 0u);
    PspMachine invalid_module;
    const PspMachine::SegmentImage alias_overlap[] = {
        {0x0880E000u, bytes, sizeof(words), sizeof(words), PspMachine::kSegmentExecutable},
        {0x8880E000u, data_bytes, sizeof(data_word), sizeof(data_word), 0u},
    };
    assert(!invalid_module.load_module(alias_overlap, 2, 0x0880E000u, 0u, 0u));
    std::uint32_t untouched = 1u;
    assert(invalid_module.memory().read32(0x0880E000u, untouched) && untouched == 0u);

    assert(!machine.start(0x0A000000u));    // unmapped entry rejected
    assert(!machine.load_segment(0x08806000u, bytes, sizeof(words), 2));
    assert(!machine.load_segment(0x08806000u, nullptr, 0, 0));
    return 0;
}
