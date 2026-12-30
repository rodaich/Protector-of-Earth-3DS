#pragma once
#include <cstdint>
#include <cstdio>
namespace psp::v1205 {
using U=std::uint32_t;using Q=std::uint64_t;
inline unsigned mode{};
inline bool audit_window{};
struct Stats{Q calls{},returns{},successful{},direct{},fallback{},pre_samples{},post_samples{},pre_digest=1469598103934665603ull,post_digest=1469598103934665603ull,outcome_digest=1469598103934665603ull;};
inline Stats stats;
inline __attribute__((always_inline)) bool enabled(){return mode>=2u;}
inline __attribute__((always_inline)) void mix(Q&h,U v){h^=v;h*=1099511628211ull;}
template<class C>inline __attribute__((always_inline)) void state(Q&h,const C&ctx,U r4,U r16){
 for(unsigned i=0;i<32;++i)mix(h,i==4?r4:i==16?r16:ctx.gpr[i]);mix(h,ctx.pc);mix(h,ctx.hi);mix(h,ctx.lo);
}
template<class C>inline __attribute__((always_inline)) void before(const C&ctx,U r4,U r16,U target){
 if(!audit_window)return;auto n=++stats.calls;mix(stats.outcome_digest,target);
 if((n&31u)==1u){++stats.pre_samples;state(stats.pre_digest,ctx,r4,r16);}
}
template<class C>inline __attribute__((always_inline)) void after(const C&ctx,U r4,U r16,bool ok){
 if(!audit_window)return;auto n=++stats.returns;if(ok)++stats.successful;mix(stats.outcome_digest,ok?1u:0u);mix(stats.outcome_digest,ctx.pc);
 if((n&31u)==1u){++stats.post_samples;state(stats.post_digest,ctx,r4,r16);}
}
inline __attribute__((always_inline)) void direct(){if(audit_window)++stats.direct;}
inline __attribute__((always_inline)) void fallback(){if(audit_window)++stats.fallback;}
inline void write(FILE*f){std::fprintf(f,"PSP_VM_CALL_DIRECT_V1205\ncalls=%llu returns=%llu successful=%llu direct=%llu fallback=%llu pre_samples=%llu post_samples=%llu pre_digest=%016llx post_digest=%016llx outcome_digest=%016llx\n",
 (unsigned long long)stats.calls,(unsigned long long)stats.returns,(unsigned long long)stats.successful,(unsigned long long)stats.direct,(unsigned long long)stats.fallback,(unsigned long long)stats.pre_samples,(unsigned long long)stats.post_samples,(unsigned long long)stats.pre_digest,(unsigned long long)stats.post_digest,(unsigned long long)stats.outcome_digest);}
}
