#include "psp_memory.hpp"
#include <cassert>
#include <cstdint>
using namespace ben10::allegrex;
int main() {
    PspMemory memory;
    auto bus=PspMemory::make_bus(memory);
    assert(bus.write32(bus.user,0x08804000u,0x12345678u));
    std::uint32_t value=0;
    assert(bus.read32(bus.user,0x08804000u,&value)&&value==0x12345678u);
    assert(bus.read32(bus.user,0x88804000u,&value)&&value==0x12345678u);
    assert(bus.write8(bus.user,0xA8804000u,0xABu));
    std::uint8_t byte=0;
    assert(bus.read8(bus.user,0x08804000u,&byte)&&byte==0xABu);
    assert(bus.write16(bus.user,0x04000010u,0xBEEFu));
    std::uint16_t half=0;
    assert(bus.read16(bus.user,0x04000010u,&half)&&half==0xBEEFu);
    assert(bus.write32(bus.user,0x00010000u,0xCAFEBABEu));
    assert(bus.read32(bus.user,0x00010000u,&value)&&value==0xCAFEBABEu);
    assert(!memory.contains(0x0A000000u,4));
    assert(memory.contains_ram(0x08804000u, 4));
    assert(memory.contains_ram(0x88804000u, 4)); // KSEG0 alias
    assert(PspMemory::normalize_address(0x88804000u) == 0x08804000u);
    assert(PspMemory::normalize_address(0xA8804000u) == 0x08804000u);
    assert(!memory.contains_ram(0x04000000u, 4)); // VRAM is not main RAM
    assert(!memory.contains(0x08804000u,0xFFFFFFFFu));
    assert(!bus.read32(bus.user,0x08804002u,&value));

    // Range checks are performed without wrapping 32-bit addresses.
    assert(!memory.contains(0xFFFFFFFFu, 2));
    assert(!memory.contains(0xFFFFFFFCu, 8));
    assert(!memory.read16(0xFFFFFFFFu, half));
    assert(!memory.read32(0xFFFFFFFCu, value));
    assert(!memory.write32(0xFFFFFFFCu, 0xDEADBEEFu));
    assert(!memory.write_block(0x08804000u, nullptr, 4));
    assert(memory.write_block(0x08804004u, nullptr, 0));

    // Bulk writes/zeroing preserve exact little-endian byte order.
    const std::uint8_t payload[] = {0x10u, 0x20u, 0x30u, 0x40u};
    assert(memory.write_block(0x08804100u, payload, sizeof(payload)));
    assert(memory.read32(0x08804100u, value) && value == 0x40302010u);
    assert(memory.zero(0x08804100u, sizeof(payload)));
    assert(memory.read32(0x08804100u, value) && value == 0u);
    assert(!memory.zero(0x09FFFFFCu, 8)); // must not cross the RAM boundary
    return 0;
}
