#pragma once
#include "psp_v53.hpp"
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace psp::v516 {
inline std::uint32_t pair(unsigned a,unsigned b) noexcept {return a|(b<<16);}
// Writes complete groups of exactly six indices (three aligned words).
// Every lane is proved in range by the caller; no change to strip winding.
inline void groups(std::uint16_t* dst,unsigned n,std::uint32_t a,std::uint32_t b,std::uint32_t c,
                   std::uint32_t da,std::uint32_t db,std::uint32_t dc) noexcept {
    if(!n)return;
#if defined(__arm__) && !defined(__thumb__) && defined(__GNUC__)
    const std::uint32_t init[6]{a,b,c,da,db,dc};
    asm volatile(
      "ldmia %[init], {r4-r9}\n\t"
      "1:\n\t"
      "stmia %[out]!, {r4-r6}\n\t"
      "add r4,r4,r7\n\t"
      "add r5,r5,r8\n\t"
      "add r6,r6,r9\n\t"
      "subs %[n],%[n],#1\n\t"
      "bne 1b\n\t"
      :[out]"+&r"(dst),[n]"+&r"(n):[init]"r"(init):"r4","r5","r6","r7","r8","r9","cc","memory");
#else
    for(unsigned i=0;i<n;++i,dst+=6,a+=da,b+=db,c+=dc){
        const std::uint32_t words[3]{a,b,c};std::memcpy(dst,words,12);
    }
#endif
}
inline unsigned emit(std::uint16_t* dst,unsigned base,unsigned n,bool strip,bool fan) noexcept {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__
    if(n<32||base>65535u||n>65536u-base)return psp::v53::emit(dst,base,n,strip,fan);
    const bool odd=(reinterpret_cast<std::uintptr_t>(dst)&2u)!=0;
    if(!strip&&!fan){
        const unsigned size=n-n%3;unsigned i=0;
        if(odd){*dst++=base;++i;}
        const unsigned blocks=(size-i)/6;
        groups(dst,blocks,pair(base+i,base+i+1),pair(base+i+2,base+i+3),pair(base+i+4,base+i+5),0x60006u,0x60006u,0x60006u);
        dst+=blocks*6;i+=blocks*6;
        for(;i<size;++i)*dst++=base+i;
        return size;
    }
    unsigned i=0;const unsigned triangles=n-2;
    if(odd){*dst++=base;*dst++=base+1;*dst++=base+2;++i;}
    const unsigned blocks=(triangles-i)/2;
    if(fan){
        const unsigned j=i+1;
        groups(dst,blocks,pair(base,base+j),pair(base+j+1,base),pair(base+j+1,base+j+2),0x20000u,2u,0x20002u);
    }else{
        const unsigned x=base+i;
        groups(dst,blocks,odd?pair(x+1,x):pair(x,x+1),odd?pair(x+2,x+1):pair(x+2,x+2),odd?pair(x+2,x+3):pair(x+1,x+3),0x20002u,0x20002u,0x20002u);
    }
    dst+=blocks*6;i+=blocks*2;
    if(i<triangles){
        if(fan){dst[0]=base;dst[1]=base+i+1;dst[2]=base+i+2;}
        else{dst[0]=base+i+(odd?1:0);dst[1]=base+i+(odd?0:1);dst[2]=base+i+2;}
    }
    return triangles*3;
#else
    return psp::v53::emit(dst,base,n,strip,fan);
#endif
}
}
