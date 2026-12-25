#pragma once
#include "psp_media_v15.hpp"
#include <array>
#include <cstdint>
namespace ben10::media_v670 {
inline unsigned mode=0;
inline std::uint64_t rows=0,audited=0,failures=0;
inline bool revoked=false;
template<bool Full> inline constexpr auto luma=[]{
    std::array<int,256> t{};
    for(unsigned i=0;i<256;++i)t[i]=Full?int(i)*256:std::max(0,int(i)-16)*298;
    return t;
}();
template<unsigned Fmt> inline void write_pixel(std::uint8_t*out,std::uint8_t r,std::uint8_t g,std::uint8_t b) noexcept {
    static_assert(Fmt<=3);
    if constexpr(Fmt==3){out[0]=r;out[1]=g;out[2]=b;out[3]=255;}
    else {
        const unsigned p=Fmt==0?((r>>3)|((g>>2)<<5)|((b>>3)<<11)):
            Fmt==1?((r>>3)|((g>>3)<<5)|((b>>3)<<10)|0x8000u):
                   ((r>>4)|((g>>4)<<4)|((b>>4)<<8)|0xf000u);
        out[0]=std::uint8_t(p);out[1]=std::uint8_t(p>>8);
    }
}
template<bool Full,unsigned Fmt> inline void native_row(const std::uint8_t*y,const std::uint8_t*u,const std::uint8_t*v,std::uint8_t*out) noexcept {
    constexpr unsigned bpp=Fmt==3?4:2;
    for(unsigned c=0;c<240;++c){
        const auto coeff=media_v15::chroma(int(u[c])-128,int(v[c])-128,Full);
        const auto a=luma<Full>[y[2*c]],b=luma<Full>[y[2*c+1]];
        write_pixel<Fmt>(out,media_v15::channel(a,coeff.r),media_v15::channel(a,coeff.g),media_v15::channel(a,coeff.b));
        write_pixel<Fmt>(out+bpp,media_v15::channel(b,coeff.r),media_v15::channel(b,coeff.g),media_v15::channel(b,coeff.b));
        out+=2*bpp;
    }
}
template<bool Full> inline void row_fmt(unsigned fmt,const std::uint8_t*y,const std::uint8_t*u,const std::uint8_t*v,std::uint8_t*out) noexcept {
    switch(fmt){
        case 0:native_row<Full,0>(y,u,v,out);break;
        case 1:native_row<Full,1>(y,u,v,out);break;
        case 2:native_row<Full,2>(y,u,v,out);break;
        case 3:native_row<Full,3>(y,u,v,out);break;
    }
}
inline void row(bool full,unsigned fmt,const std::uint8_t*y,const std::uint8_t*u,const std::uint8_t*v,std::uint8_t*out) noexcept {
    if(full)row_fmt<true>(fmt,y,u,v,out);else row_fmt<false>(fmt,y,u,v,out);
}
}
