#pragma once

#include "allegrex_core.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ben10::allegrex {

// PSP address-space subset: 32 MiB main RAM, 2 MiB VRAM and 16 KiB
// scratchpad. Cached/uncached user and kernel aliases (including KSEG1)
// are normalized to physical addresses.
// MMIO, TLB and hardware registers are deliberately not emulated here.
class PspMemory {
public:
    static constexpr std::uint32_t kRamBase = 0x08000000u;
    static constexpr std::size_t kRamSize = 32u * 1024u * 1024u;
    static constexpr std::uint32_t kVramBase = 0x04000000u;
    static constexpr std::size_t kVramSize = 2u * 1024u * 1024u;
    static constexpr std::uint32_t kScratchBase = 0x00010000u;
    static constexpr std::size_t kScratchSize = 16u * 1024u;

    PspMemory();
    static std::uint32_t normalize_address(std::uint32_t address);
    bool read8(std::uint32_t address, std::uint8_t &value) const;
    bool read16(std::uint32_t address, std::uint16_t &value) const;
    bool read32(std::uint32_t address, std::uint32_t &value) const;
    bool write8(std::uint32_t address, std::uint8_t value);
    bool write16(std::uint32_t address, std::uint16_t value);
    bool write32(std::uint32_t address, std::uint32_t value);
    bool contains(std::uint32_t address, std::size_t length) const;
    bool contains_ram(std::uint32_t address, std::size_t length) const;
    bool write_block(std::uint32_t address, const std::uint8_t *data, std::size_t length);
    bool zero(std::uint32_t address, std::size_t length);
    std::uint8_t *ram_data() { return ram_.data(); }
    const std::uint8_t *ram_data() const { return ram_.data(); }
    static Bus make_bus(PspMemory &memory);

private:
    struct Region { std::uint8_t *data; std::size_t size; std::uint32_t base; };
    struct ConstRegion { const std::uint8_t *data; std::size_t size; std::uint32_t base; };
    bool locate(std::uint32_t address, std::size_t length, Region &region,
                std::size_t &offset);
    bool locate(std::uint32_t address, std::size_t length, ConstRegion &region,
                std::size_t &offset) const;
    std::vector<std::uint8_t> ram_, vram_, scratch_;
};

} // namespace ben10::allegrex
