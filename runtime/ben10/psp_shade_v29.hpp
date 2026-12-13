#pragma once
#include <array>
#include <cstdint>
namespace ben10::v29 {
inline bool enabled=true;
using Color=std::array<std::uint8_t,4>;
// Exact shortcuts for the reference GE texture combine operation. No blend,
// depth or guest writes are removed. Return false for the general shader.
inline bool shade_shortcut(std::uint32_t func,Color color,Color texel,Color &out) noexcept {
    const bool alpha=(func&0x100u)!=0;
    const bool doubled=(func&0x10000u)!=0;
    if(doubled)return false;
    if((func&7u)==3u) {
        out=texel;if(!alpha)out[3]=color[3];return true;
    }
    if((func&7u)==0u && color[0]==255u && color[1]==255u && color[2]==255u) {
        out=texel;
        out[3]=alpha?static_cast<std::uint8_t>(unsigned(color[3])*texel[3]/255u):color[3];
        return true;
    }
    return false;
}
}
