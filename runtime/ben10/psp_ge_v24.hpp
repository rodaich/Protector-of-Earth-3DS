#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <cstdio>
namespace ben10::v24 {
// Bounded sampled program-counter histogram. No guest code is copied.
struct HotPc {
    struct Slot {std::uint32_t pc{}, hits{};};
    std::array<Slot,2048> slots{};
    std::uint32_t dropped{};
    bool enabled{};
    void note(std::uint32_t pc) noexcept {
        if(!enabled)return;
        pc&=0x1fffffffu;
        if(pc<0x08000000u || pc>=0x0c000000u || (pc&3u))return;
        auto &slot=slots[((pc>>2u)^(pc>>13u))&(slots.size()-1u)];
        if(!slot.hits || slot.pc==pc) {
            slot.pc=pc;if(slot.hits!=0xffffffffu)++slot.hits;
        } else if(dropped!=0xffffffffu) ++dropped;
    }
    void write(std::FILE *f,const char *boot_sha) const {
        std::fprintf(f,"PSP_HOT_PC_V24\nboot_sha256=%s\n",boot_sha);
        for(const auto &slot:slots)if(slot.hits)
            std::fprintf(f,"%08lx %lu\n",static_cast<unsigned long>(slot.pc),static_cast<unsigned long>(slot.hits));
    }
};
inline HotPc hot_pc;
}
