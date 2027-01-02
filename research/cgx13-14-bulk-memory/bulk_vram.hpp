#pragma once
// Guarded exact original byte-fill loop. No new GuestMemory ABI or private state.
#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <algorithm>
#include "psprecomp/runtime.hpp"
namespace psp::v13bulk {
inline std::function<void(std::uint32_t,std::size_t)> run_observer;
inline bool enabled{},configured{};inline std::uint64_t calls{},bytes{},grouped_bytes{},fallback_bytes{},refused{};
inline bool try_fill(psprecomp::AllegrexContext&ctx,psprecomp::GuestMemory&m){
 if(!enabled)return false;
 const auto dst=ctx.gpr[4],n=ctx.gpr[6];const auto v=static_cast<std::uint8_t>(ctx.gpr[5]);
 constexpr auto start=psprecomp::GuestMemory::kVramPhysicalBase;
 // Exact ordinary first physical EDRAM window only; no mirror crossing,
 // no wrap, no active snapshot/read audit/write watch; observer must opt in.
 if(!run_observer||n<64||dst<start||dst>=start+m.vram_size()||n>m.vram_size()-(dst-start)){++refused;return false;}
#if defined(PSP_V24_AUDIT)
 if(m.v24_audit_enabled){++refused;return false;}
#endif
 if(!m.aot_fast_view().v403_span(psprecomp::GuestMemory::kPhysicalBase,1)){++refused;return false;}
 auto*p=m.raw_pointer(dst,n);if(!p){++refused;return false;}
 const auto before=m.vram_writes();
 // Commit FIRST original store normally: performs exact accounting, first
 // write metadata, observer/drain and target update before subsequent bytes.
 m.aot_store8(dst,v);auto const after=m.vram_writes();
 const auto remaining=n-1u;
 // If the first observer itself wrote to VRAM or changed accounting in an
 // unexpected way, preserve each original remaining store individually.
 const bool ordinary=after.operations-before.operations==1u&&after.bytes-before.bytes==1u&&after.color-before.color<=1u&&after.depth-before.depth<=1u;
 if(!ordinary){for(std::uint32_t i=1;i<n;++i)m.aot_store8(dst+i,v);fallback_bytes+=remaining;}
 else{
  // The underlying non-const GuestMemory owns this public diagnostic record;
  // no const object is modified. Match the old per-byte accounting exactly.
  auto&w=const_cast<psprecomp::GuestMemory::VramWrites&>(m.vram_writes());
  w.operations+=remaining;w.bytes+=remaining;w.color+=(after.color-before.color)*remaining;w.depth+=(after.depth-before.depth)*remaining;
  w.minimum=std::min(w.minimum,dst+1u);w.maximum=std::max(w.maximum,dst+n-1u);
  std::uint64_t changed=0;for(std::uint32_t i=1;i<n;++i)changed+=p[i]!=v;w.changed+=changed;
  std::memset(p+1,v,remaining);run_observer(dst+1u,remaining);grouped_bytes+=remaining;
 }
 // Original do-while fill loop: r7/r6 decrement through unsigned -1;
 // r9 final previous count=0; r8 advances. Caller resumes original return tail.
 ctx.gpr[6]=ctx.gpr[7]=0xffffffffu;ctx.gpr[8]=dst+n;ctx.gpr[9]=0;
 ++calls;bytes+=n;return true;
}
inline std::string report(){return "mode="+std::to_string(configured)+" calls="+std::to_string(calls)+" bytes="+std::to_string(bytes)+" grouped_bytes="+std::to_string(grouped_bytes)+" fallback_bytes="+std::to_string(fallback_bytes)+" refused="+std::to_string(refused);}
}
