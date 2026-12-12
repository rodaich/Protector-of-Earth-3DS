#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace ben10::ge_v20 {
constexpr std::size_t max_snapshot=512u*1024u;
constexpr std::size_t snapshot_budget=1024u*1024u;
// Address is not a decode parameter. Caller MUST verify every source and CLUT byte.
inline bool same_texture_meta(const std::array<std::uint32_t,12>& a,
                              const std::array<std::uint32_t,12>& b) {
    for(std::size_t i=1;i<a.size();++i) if(a[i]!=b[i]) return false;
    return true;
}
// White modulation and replace are common UI and world-material modes.
// Color doubling remains on the original fragment path.
inline bool shade_common(std::uint32_t func, const std::array<std::uint8_t,4>& color,
                         const std::array<std::uint8_t,4>& texel,
                         std::array<std::uint8_t,4>& out) {
    if(func & 0x10000u) return false;
    const auto mode=func & 7u;
    if(mode==3u) {
        out=texel;
        if(!(func & 0x100u)) out[3]=color[3];
        return true;
    }
    if(mode==0u && color[0]==255 && color[1]==255 && color[2]==255) {
        out=texel;
        out[3]=(func & 0x100u)?static_cast<std::uint8_t>(color[3]*texel[3]/255):color[3];
        return true;
    }
    return false;
}
}
