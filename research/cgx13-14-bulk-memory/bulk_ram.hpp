#pragma once
#include <cstring>
#include <cstdint>
#include <string>
#include "psprecomp/runtime.hpp"
namespace psp::v14bulk {
inline bool enabled{},configured{};inline std::uint64_t calls{},bytes{},refused{};
inline bool try_copy(psprecomp::AllegrexContext&c,psprecomp::GuestMemory&m){
 if(!enabled)return false;const std::uint32_t dst=c.gpr[4],src=c.gpr[5],n=c.gpr[6];
 constexpr auto ram=psprecomp::GuestMemory::kPhysicalBase;constexpr std::uint32_t code_begin=0x08804000u,code_end=0x088eab74u;
 const auto dend=std::uint64_t(dst)+n,send=std::uint64_t(src)+n,end=std::uint64_t(ram)+m.size();
 // Pure ordinary RAM, no write watch, no snapshot, no code writes, no
 // uncertain overlap: the byte-loop's forward overlap semantics stay original.
 if(n<32||dst<ram||src<ram||dend>end||send>end||(dst<code_end&&dend>code_begin)||
    (dst!=src&&dst<send&&src<dend)||!m.aot_fast_view().v403_span(ram,1)){++refused;return false;}
 auto*d=m.raw_pointer(dst,n);auto*s=static_cast<const psprecomp::GuestMemory&>(m).raw_pointer(src,n);if(!d||!s){++refused;return false;}
 if(dst!=src)std::memcpy(d,s,n);
 // Exact original return-tail register state from the verified forward loop.
 c.gpr[2]=dst;c.gpr[4]=c.gpr[6]=0xffffffffu;c.gpr[5]=src+n;c.gpr[7]=dst+n;c.gpr[8]=0;++calls;bytes+=n;return true;
}
inline std::string report(){return "mode="+std::to_string(configured)+" calls="+std::to_string(calls)+" bytes="+std::to_string(bytes)+" refused="+std::to_string(refused);}
}
