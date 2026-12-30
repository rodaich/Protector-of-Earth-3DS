#pragma once
#include "psp_vm_hot_operand_v1182.hpp"
namespace psp::v1183 {
struct Stats{std::uint64_t dispatches{},sampled{},stores{},direct{},fallback{},budget{};
 std::uint64_t dispatch_digest=1469598103934665603ull,store_digest=1469598103934665603ull;};
inline Stats stats;
template<class C>inline __attribute__((always_inline)) void dispatch(const C&ctx,std::uint32_t r4,std::uint32_t r16,std::uint32_t target){
 if(!psp::v1182::audit_window)return;
 auto n=++stats.dispatches;psp::v1182::mix(stats.dispatch_digest,target);
 if((n&15u)==1u){++stats.sampled;psp::v1182::state(stats.dispatch_digest,ctx,r4,r16);}
}
template<class M>inline __attribute__((always_inline)) void store(const M&m,std::uint32_t a,std::uint32_t v){
 if(psp::v1182::audit_window){++stats.stores;psp::v1182::mix(stats.store_digest,a);psp::v1182::mix(stats.store_digest,v);}
 m.aot_store32(a,v);
}
inline __attribute__((always_inline)) void mark(std::uint64_t Stats::*p){if(psp::v1182::audit_window)++(stats.*p);}
inline void write(FILE*f){
 std::fprintf(f,"PSP_VM_SUBTYPE_V1183\ndispatches=%llu sampled=%llu stores=%llu dispatch_digest=%016llx store_digest=%016llx direct=%llu fallback=%llu budget=%llu\n",
  (unsigned long long)stats.dispatches,(unsigned long long)stats.sampled,(unsigned long long)stats.stores,
  (unsigned long long)stats.dispatch_digest,(unsigned long long)stats.store_digest,
  (unsigned long long)stats.direct,(unsigned long long)stats.fallback,(unsigned long long)stats.budget);
}
}
