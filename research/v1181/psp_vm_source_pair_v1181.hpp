#pragma once
#include <cstdint>
#include <cstdio>
namespace psp::v1181 {
inline unsigned mode{}; // 0=off, 1=baseline audit, 2=compiled audit, 3=fast
inline bool audit_window{};
struct Stats {
    std::uint64_t decoded{},sampled{},stores{},first{},second{},second_mismatch{},stack_refused{},target_mismatch{},budget_exit{};
    std::uint64_t context_digest=1469598103934665603ull,store_digest=1469598103934665603ull;
};
inline Stats stats;
inline __attribute__((always_inline)) bool enabled(){return mode>=2;}
inline __attribute__((always_inline)) void mix(std::uint64_t&h,std::uint32_t x){h^=x;h*=1099511628211ull;}
inline __attribute__((always_inline)) void audit_store(std::uint32_t addr,unsigned width,std::uint32_t value){
    if(!audit_window)return;
    ++stats.stores;auto&h=stats.store_digest;mix(h,addr);mix(h,width);mix(h,width==1?(value&255u):width==2?(value&65535u):value);
}
template<class C>inline __attribute__((always_inline)) void audit_decode(const C&ctx,std::uint32_t r4,std::uint32_t r16){
    if(!audit_window)return;
    const auto n=++stats.decoded;
    audit_store(ctx.gpr[29]+44u,4u,r4);
    if((n&31u)!=1u)return;
    ++stats.sampled;auto&h=stats.context_digest;
    for(unsigned i=0;i<32;++i)mix(h,i==4?r4:i==16?r16:ctx.gpr[i]);
    mix(h,ctx.pc);mix(h,ctx.hi);mix(h,ctx.lo);
}
template<unsigned W,class M>inline __attribute__((always_inline)) void store(const M&m,std::uint32_t a,std::uint32_t v){
    audit_store(a,W,v);
    if constexpr(W==1)m.aot_store8(a,v);else if constexpr(W==2)m.aot_store16(a,v);else m.aot_store32(a,v);
}
inline __attribute__((always_inline)) void mark(std::uint64_t Stats::*field){if(audit_window)++(stats.*field);}
inline void write(FILE*f){
    std::fprintf(f,"PSP_VM_SOURCE_PAIR_V1181\nmode=%u decoded=%llu sampled=%llu stores=%llu context_digest=%016llx store_digest=%016llx first=%llu second=%llu second_mismatch=%llu stack_refused=%llu target_mismatch=%llu budget_exit=%llu\n",mode,
      (unsigned long long)stats.decoded,(unsigned long long)stats.sampled,(unsigned long long)stats.stores,
      (unsigned long long)stats.context_digest,(unsigned long long)stats.store_digest,
      (unsigned long long)stats.first,(unsigned long long)stats.second,(unsigned long long)stats.second_mismatch,
      (unsigned long long)stats.stack_refused,(unsigned long long)stats.target_mismatch,(unsigned long long)stats.budget_exit);
}
}
