#include "psp_memory.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace ben10::allegrex {
namespace {
bool range(std::uint32_t address, std::size_t length,
           std::uint32_t base, std::size_t size, std::size_t &offset) {
    if (address < base)
        return false;
    const std::uint64_t delta =
        static_cast<std::uint64_t>(address) - static_cast<std::uint64_t>(base);
    if (delta > size || length > size - static_cast<std::size_t>(delta))
        return false;
    offset = static_cast<std::size_t>(delta);
    return true;
}

bool bus_r8(void *p, std::uint32_t a, std::uint8_t *v) {
    return p && v && static_cast<PspMemory *>(p)->read8(a, *v);
}
bool bus_r16(void *p, std::uint32_t a, std::uint16_t *v) {
    return p && v && static_cast<PspMemory *>(p)->read16(a, *v);
}
bool bus_r32(void *p, std::uint32_t a, std::uint32_t *v) {
    return p && v && static_cast<PspMemory *>(p)->read32(a, *v);
}
bool bus_w8(void *p, std::uint32_t a, std::uint8_t v) {
    return p && static_cast<PspMemory *>(p)->write8(a, v);
}
bool bus_w16(void *p, std::uint32_t a, std::uint16_t v) {
    return p && static_cast<PspMemory *>(p)->write16(a, v);
}
bool bus_w32(void *p, std::uint32_t a, std::uint32_t v) {
    return p && static_cast<PspMemory *>(p)->write32(a, v);
}
} // namespace

PspMemory::PspMemory()
    : ram_(kRamSize), vram_(kVramSize), scratch_(kScratchSize) {}

std::uint32_t PspMemory::normalize_address(std::uint32_t address) {
    // PSP cached/uncached user and kernel views share physical backing.
    // Preserve the legacy KSEG1 mapping, then strip the PSP kernel
    // (bit 31) and uncached (bit 30) flags for the remaining views.
    if ((address & 0xE0000000u) == 0xA0000000u)
        return address & 0x1FFFFFFFu;
    return address & 0x3FFFFFFFu;
}

bool PspMemory::locate(std::uint32_t address, std::size_t length,
                       Region &region, std::size_t &offset) {
    address = normalize_address(address);
    if (range(address, length, kRamBase, ram_.size(), offset)) {
        region = {ram_.data(), ram_.size(), kRamBase};
        return true;
    }
    if (range(address, length, kVramBase, vram_.size(), offset)) {
        region = {vram_.data(), vram_.size(), kVramBase};
        return true;
    }
    if (range(address, length, kScratchBase, scratch_.size(), offset)) {
        region = {scratch_.data(), scratch_.size(), kScratchBase};
        return true;
    }
    return false;
}

bool PspMemory::locate(std::uint32_t address, std::size_t length,
                       ConstRegion &region, std::size_t &offset) const {
    address = normalize_address(address);
    if (range(address, length, kRamBase, ram_.size(), offset)) {
        region = {ram_.data(), ram_.size(), kRamBase};
        return true;
    }
    if (range(address, length, kVramBase, vram_.size(), offset)) {
        region = {vram_.data(), vram_.size(), kVramBase};
        return true;
    }
    if (range(address, length, kScratchBase, scratch_.size(), offset)) {
        region = {scratch_.data(), scratch_.size(), kScratchBase};
        return true;
    }
    return false;
}

bool PspMemory::contains(std::uint32_t address, std::size_t length) const {
    ConstRegion region{};
    std::size_t offset = 0;
    return locate(address, length, region, offset);
}

bool PspMemory::contains_ram(std::uint32_t address, std::size_t length) const {
    std::size_t offset = 0;
    return range(normalize_address(address), length, kRamBase, kRamSize, offset);
}

bool PspMemory::read8(std::uint32_t address, std::uint8_t &value) const {
    ConstRegion region{};
    std::size_t offset = 0;
    if (!locate(address, 1, region, offset))
        return false;
    value = region.data[offset];
    return true;
}

bool PspMemory::read16(std::uint32_t address, std::uint16_t &value) const {
    if ((address & 1u) != 0u)
        return false;
    ConstRegion region{};
    std::size_t offset = 0;
    if (!locate(address, 2, region, offset))
        return false;
    value = static_cast<std::uint16_t>(region.data[offset]) |
            (static_cast<std::uint16_t>(region.data[offset + 1]) << 8);
    return true;
}

bool PspMemory::read32(std::uint32_t address, std::uint32_t &value) const {
    if ((address & 3u) != 0u)
        return false;
    ConstRegion region{};
    std::size_t offset = 0;
    if (!locate(address, 4, region, offset))
        return false;
    value = static_cast<std::uint32_t>(region.data[offset]) |
            (static_cast<std::uint32_t>(region.data[offset + 1]) << 8) |
            (static_cast<std::uint32_t>(region.data[offset + 2]) << 16) |
            (static_cast<std::uint32_t>(region.data[offset + 3]) << 24);
    return true;
}

bool PspMemory::write8(std::uint32_t address, std::uint8_t value) {
    Region region{};
    std::size_t offset = 0;
    if (!locate(address, 1, region, offset))
        return false;
    region.data[offset] = value;
    return true;
}

bool PspMemory::write16(std::uint32_t address, std::uint16_t value) {
    if ((address & 1u) != 0u)
        return false;
    Region region{};
    std::size_t offset = 0;
    if (!locate(address, 2, region, offset))
        return false;
    region.data[offset] = static_cast<std::uint8_t>(value);
    region.data[offset + 1] = static_cast<std::uint8_t>(value >> 8);
    return true;
}

bool PspMemory::write32(std::uint32_t address, std::uint32_t value) {
    if ((address & 3u) != 0u)
        return false;
    Region region{};
    std::size_t offset = 0;
    if (!locate(address, 4, region, offset))
        return false;
    for (unsigned i = 0; i < 4; ++i)
        region.data[offset + i] = static_cast<std::uint8_t>(value >> (i * 8));
    return true;
}

bool PspMemory::write_block(std::uint32_t address,
                            const std::uint8_t *data, std::size_t length) {
    if ((length != 0 && data == nullptr) || !contains(address, length))
        return false;
    if (length == 0)
        return true;
    Region region{};
    std::size_t offset = 0;
    if (!locate(address, length, region, offset))
        return false;
    // ram_data() may point into the destination region itself.
    std::memmove(region.data + offset, data, length);
    return true;
}

bool PspMemory::zero(std::uint32_t address, std::size_t length) {
    if (!contains(address, length))
        return false;
    if (length == 0)
        return true;
    Region region{};
    std::size_t offset = 0;
    if (!locate(address, length, region, offset))
        return false;
    std::fill(region.data + offset, region.data + offset + length, 0);
    return true;
}

Bus PspMemory::make_bus(PspMemory &memory) {
    Bus bus{};
    bus.user = &memory;
    bus.read8 = bus_r8;
    bus.read16 = bus_r16;
    bus.read32 = bus_r32;
    bus.write8 = bus_w8;
    bus.write16 = bus_w16;
    bus.write32 = bus_w32;
    return bus;
}

} // namespace ben10::allegrex
