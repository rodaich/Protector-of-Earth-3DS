#include "psp_machine.hpp"

#include <cassert>
#include <cstdint>

using namespace ben10::allegrex;

int main() {
    PspMachine machine;
    // addiu r2,r0,42 ; addiu r3,r2,1 ; sw r3,0(r4) ; loop: j loop ; nop
    const std::uint32_t words[] = {
        0x2402002Au, 0x24430001u, 0xAC830000u, 0x08004003u, 0x00000000u
    };
    const auto *bytes = reinterpret_cast<const std::uint8_t *>(words);
    assert(machine.load_segment(0x08804000u, bytes, sizeof(words), sizeof(words) + 16));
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
    assert(!machine.load_segment(0x08804000u, bytes, sizeof(words), 2));
    return 0;
}
