#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
namespace psp::v36 {
// Fixed-size PSP scanout -> RGBA8 texture. The inner loop visits each 8x8
// PICA tile with constant Morton x offsets; no per-pixel tile division.
constexpr std::uint32_t morton_x[8]{0,1,4,5,16,17,20,21};
template<class Read16>
inline void tile_scanout(std::uint32_t* dst,const std::uint8_t* src,
                         std::uint32_t stride,std::uint32_t bpp,Read16&& read16) {
    for(std::uint32_t y=0;y<272;++y) {
        const auto ty=511u-y;
        const auto row=((ty>>3)*64u)*64u + morton_x[ty&7u]*2u;
        const auto* line=src ? src+std::size_t(y)*stride*bpp : nullptr;
        for(std::uint32_t tx=0;tx<60;++tx) {
            auto* tile=dst+row+tx*64u;
            if(!line) {
                for(auto x:morton_x) tile[x]=0x000000FFu;
            } else if(bpp==4) {
                auto* in=line+tx*32u;
                for(unsigned x=0;x<8;++x) {
                    std::uint32_t rgba;
                    std::memcpy(&rgba,in+x*4u,4);
                    // Preserve original RGB, force alpha; ARM11 has REV.
                    tile[morton_x[x]]=__builtin_bswap32(rgba | 0xFF000000u);
                }
            } else {
                auto* in=line+tx*16u;
                for(unsigned x=0;x<8;++x) {
                    const auto c=read16(std::uint16_t(in[x*2u]|(in[x*2u+1u]<<8)));
                    tile[morton_x[x]]=__builtin_bswap32(c|0xFF000000u);
                }
            }
        }
    }
}
}
