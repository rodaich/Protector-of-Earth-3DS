#pragma once
// Exact adapter for CitroGX Words (MIT; see vendor/LICENSE).  No change to
// PSP GE semantics or Citro3D context; only an already-approved command write.
#include "vendor/words.hpp"
#include <cstdint>
#include <cstddef>
namespace cgx01 {
using U = std::uint32_t;
// Libctru GPUCMD_Add: value, header OR extra count, remaining parameters,
// zero word pad for even parameter count.  Admit only shapes directly supported
// by the unmodified CitroGX writer; everything else uses the real library.
inline bool emit(U* buffer,U size,U& off,U header,const U* values,U count) {
    constexpr U allowed=0x800f03ffu;
    if (!buffer||!values||!count||count>256u||(header&~allowed)||off>size||
        (off&1u)) return false;
    const U words=count+1u+((count&1u)==0u);
    if(words>size-off) return false;
    // The caller's source must not alias the destination for multiword copies.
    // Single writes capture the source before touching the destination.
    const U reg=header&0x3ffu,mask=(header>>16)&15u;
    const bool incremental=(header>>31)!=0;
    if(count==1u&&!incremental){
        const U value=*values;
        citrogx::Words out(buffer+off,buffer+size);
        out.one(reg,value,mask);off+=2u;return true;
    }
    if(!incremental||mask!=15u||reg+count-1u>0x3ffu)return false;
    const auto a=reinterpret_cast<std::uintptr_t>(values), b=reinterpret_cast<std::uintptr_t>(buffer+off);
    const auto as=std::uintptr_t(count)*sizeof(U), bs=std::uintptr_t(words)*sizeof(U);
    if(a<=b ? b-a<as : a-b<bs)return false;
    citrogx::Words out(buffer+off,buffer+size);
    out.run(reg,values,count);off+=words;return true;
}
}
