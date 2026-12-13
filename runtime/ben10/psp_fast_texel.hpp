#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace ben10 {
// Direct, live guest-memory view. No decoded snapshot: render-to-texture
// aliasing keeps the same visibility as the reference per-texel read.
// Only contiguous, verified layouts take the fast path.
struct FastTexelView {
    using Rgba = std::array<std::uint8_t,4>;
    const std::uint8_t *base{};
    std::uint32_t row_bytes{}, format{}, bits{};
    std::size_t span_bytes{};
    bool swizzled{};
    std::array<Rgba,256> palette{};
    template<class Memory, class Texture, class Registers>
    void init(Memory &memory, const Texture &t, const Registers &g) {
        base=nullptr;span_bytes=0;
        if(t.format>5u || !t.width || !t.height || t.stride<t.width ||
            t.width>1024u || t.height>1024u || t.stride>65535u) return;
        constexpr std::uint32_t bpp[]={16,16,16,32,4,8};
        bits=bpp[t.format];format=t.format;swizzled=t.swizzled;
        const std::uint64_t rb=std::uint64_t(t.stride)*bits/8u;
        if(!rb || (swizzled && rb%16u) || (bits==4u && t.stride%2u))return;
        row_bytes=static_cast<std::uint32_t>(rb);
        const std::uint64_t xb=std::uint64_t(t.width-1u)*bits/8u, y=t.height-1u;
        const std::uint64_t last=swizzled?
            ((y/8u)*(rb/16u)+xb/16u)*128u+(y%8u)*16u+xb%16u:
            y*rb+xb;
        const auto span=last+(bits>=8u?bits/8u:1u);
        if(span>16u*1024u*1024u || std::uint64_t(t.address)+span>0x100000000ull)return;
        base=memory.raw_pointer(t.address,static_cast<std::size_t>(span));
        if(base) span_bytes=static_cast<std::size_t>(span);
        if(!base || format<4u)return;
        const auto cf=g.reg[0xC5]&0xffffffu;
        const auto shift=(cf>>2u)&31u, mask=(cf>>8u)&255u, start=(cf>>16u)&31u;
        for(std::uint32_t n=0;n<(bits==4u?16u:256u);++n){
            const auto i=(((n>>shift)&mask)|(start<<4u))&511u;
            const auto word=g.clut[(i>>1u)&255u];
            const auto entry=(cf&3u)==3u?g.clut[i&255u]:((i&1u)?word>>16u:word&65535u);
            palette[n]=t.clut_format==3u?unpack32(entry):unpack16(entry,t.clut_format);
        }
    }
    static Rgba unpack32(std::uint32_t c) {
        return {std::uint8_t(c),std::uint8_t(c>>8u),std::uint8_t(c>>16u),std::uint8_t(c>>24u)};
    }
    static Rgba unpack16(std::uint32_t c,std::uint32_t f) {
        const auto x5=[](std::uint32_t v){return std::uint8_t((v<<3u)|(v>>2u));};
        const auto x6=[](std::uint32_t v){return std::uint8_t((v<<2u)|(v>>4u));};
        if(f==0u)return {x5(c&31u),x6((c>>5u)&63u),x5((c>>11u)&31u),255};
        if(f==1u)return {x5(c&31u),x5((c>>5u)&31u),x5((c>>10u)&31u),std::uint8_t(c>>15u?255:0)};
        return {std::uint8_t((c&15u)*17u),std::uint8_t(((c>>4u)&15u)*17u),
            std::uint8_t(((c>>8u)&15u)*17u),std::uint8_t(((c>>12u)&15u)*17u)};
    }
    Rgba sample(std::uint32_t x,std::uint32_t y) const {
        const auto xb=x*bits/8u;
        const auto off=swizzled?((y/8u)*(row_bytes/16u)+xb/16u)*128u+(y%8u)*16u+xb%16u:y*row_bytes+xb;
        const auto *p=base+off;
        if(format==4u)return palette[(p[0]>>((x&1u)*4u))&15u];
        if(format==5u)return palette[p[0]];
        if(format==3u)return {p[0],p[1],p[2],p[3]};
        return unpack16(std::uint32_t(p[0])|(std::uint32_t(p[1])<<8u),format);
    }
};
}
