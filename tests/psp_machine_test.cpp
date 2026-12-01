#include "psp_machine.hpp"

#include <cassert>
#include <cstdint>

using namespace ben10::allegrex;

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
    std::uint32_t bss = 1;
    assert(machine.memory().read32(0x08804014u, bss) && bss == 0u);
    assert(machine.start(0x08804000u));
    machine.cpu().gpr[4] = 0x08804100u;
    assert(machine.run(3) == Fault::None);
    std::uint32_t stored = 0;
    assert(machine.memory().read32(0x08804100u, stored) && stored == 43u);
    assert(machine.cpu().gpr[2] == 42u && machine.cpu().gpr[3] == 43u);
    assert(machine.run(10) == Fault::None); // loop remains within budget
    assert(!machine.start(0x0A000000u));    // unmapped entry rejected
    assert(!machine.load_segment(0x08806000u, bytes, sizeof(words), 2));
    assert(!machine.load_segment(0x08806000u, nullptr, 0, 0));
    return 0;
}
