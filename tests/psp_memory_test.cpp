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
    assert(!memory.contains(0x08804000u,0xFFFFFFFFu));
    assert(!bus.read32(bus.user,0x08804002u,&value));
    return 0;
}
