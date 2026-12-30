#pragma once
#include <cstdint>
#include <cstdio>
namespace psp::v1182 {
inline unsigned mode{}; // 0=off, 1=baseline audit, 2=direct audit, 3=fast
inline bool audit_window{};
struct Stats {
 std::uint64_t decoded{},sampled{},stack_stores{},post66{},post130{},direct66{},direct130{},stack_refused{},slow_table{},target_mismatch{},slow_base{},budget_exit{};
 std::uint64_t context_digest=1469598103934665603ull,stack_digest=1469598103934665603ull,post_digest=1469598103934665603ull;
};
inline Stats stats;
inline __attribute__((always_inline)) bool enabled(){return mode>=2;}
inline __attribute__((always_inline)) void mix(std::uint64_t&h,std::uint32_t x){h^=x;h*=1099511628211ull;}
template<class C>inline __attribute__((always_inline)) void state(std::uint64_t&h,const C&ctx,std::uint32_t r4,std::uint32_t r16){
 for(unsigned i=0;i<32;++i)mix(h,i==4?r4:i==16?r16:ctx.gpr[i]);mix(h,ctx.pc);mix(h,ctx.hi);mix(h,ctx.lo);
}
template<class C>inline __attribute__((always_inline)) void decode(const C&ctx,std::uint32_t r4,std::uint32_t r16){
 if(!audit_window)return;
 auto n=++stats.decoded;++stats.stack_stores;mix(stats.stack_digest,ctx.gpr[29]+44u);mix(stats.stack_digest,r4);
 if((n&31u)==1u){++stats.sampled;state(stats.context_digest,ctx,r4,r16);}
}
template<unsigned Op,class C>inline __attribute__((always_inline)) void post(const C&ctx,std::uint32_t r4,std::uint32_t r16){
 if(!audit_window)return;
 static_assert(Op==66||Op==130);
 if constexpr(Op==66)++stats.post66;else ++stats.post130;
 mix(stats.post_digest,Op);state(stats.post_digest,ctx,r4,r16);
}
inline __attribute__((always_inline)) void mark(std::uint64_t Stats::*field){if(audit_window)++(stats.*field);}
inline void write(FILE*f){
 std::fprintf(f,"PSP_VM_HOT_OPERAND_V1182\nmode=%u decoded=%llu sampled=%llu stack_stores=%llu post66=%llu post130=%llu context_digest=%016llx stack_digest=%016llx post_digest=%016llx direct66=%llu direct130=%llu stack_refused=%llu slow_table=%llu target_mismatch=%llu slow_base=%llu budget_exit=%llu\n",mode,
  (unsigned long long)stats.decoded,(unsigned long long)stats.sampled,(unsigned long long)stats.stack_stores,(unsigned long long)stats.post66,(unsigned long long)stats.post130,
  (unsigned long long)stats.context_digest,(unsigned long long)stats.stack_digest,(unsigned long long)stats.post_digest,
  (unsigned long long)stats.direct66,(unsigned long long)stats.direct130,(unsigned long long)stats.stack_refused,(unsigned long long)stats.slow_table,
  (unsigned long long)stats.target_mismatch,(unsigned long long)stats.slow_base,(unsigned long long)stats.budget_exit);
}
}
