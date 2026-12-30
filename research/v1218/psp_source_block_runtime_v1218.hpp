#pragma once
#include "psp_script_load_binder_v1196.hpp"
#include "psp_script_dense_registry_v1206.hpp"
#include "v1195-generated-hash-map-private.hpp"
#include "v1196-load-identities-private.hpp"
#include <cstdint>
#include <cstdio>
namespace psp::v1218 {
using U=std::uint32_t;using Q=std::uint64_t;
using Registry=psp::v1206::DenseRegistry<8192,64,64>;
inline Registry registry;
inline psp::v1196::Binder<psp::v1196::LoadIdentity,psp::v1195::Descriptor,
 psp::v1196::identity_count,psp::v1195::descriptor_count,Registry,32> binder(psp::v1196::identities,psp::v1195::descriptors,registry);
inline unsigned mode{}; // 0 off, 1 original audit, 2 native audit, 3 fast
inline bool audit_window{};
struct Stats{
 Q decoded{},sampled{},post_count{},post_sampled{},stores{},entries{},steps{},terminal{},word_mismatch{},pc_mismatch{},stack_refused{},table_refused{},target_mismatch{},budget_exit{},base_refused{};
 Q context_digest=1469598103934665603ull,post_digest=1469598103934665603ull,store_digest=1469598103934665603ull;
};
inline Stats stats;
inline __attribute__((always_inline)) bool enabled(){return mode>=2u;}
inline __attribute__((always_inline)) void mix(Q&h,U v){h^=v;h*=1099511628211ull;}
template<class C>inline __attribute__((always_inline)) void state(Q&h,const C&ctx,U r4,U r16){
 for(unsigned i=0;i<32;++i)mix(h,i==4?r4:i==16?r16:ctx.gpr[i]);mix(h,ctx.pc);mix(h,ctx.hi);mix(h,ctx.lo);
}
inline __attribute__((always_inline)) void audit_store(U addr,unsigned width,U value){
 if(!audit_window)return;++stats.stores;mix(stats.store_digest,addr);mix(stats.store_digest,width);
 mix(stats.store_digest,width==1?(value&255u):width==2?(value&65535u):value);
}
template<class C>inline __attribute__((always_inline)) void decode(const C&ctx,U r4,U r16){
 if(!audit_window)return;auto n=++stats.decoded;audit_store(ctx.gpr[29]+44u,4u,r4);
 if((n&31u)==1u){++stats.sampled;state(stats.context_digest,ctx,r4,r16);}
}
template<class C>inline __attribute__((always_inline)) void post(const C&ctx,U r4,U r16){
 if(!audit_window)return;auto n=++stats.post_count;
 if((n&31u)==1u){++stats.post_sampled;state(stats.post_digest,ctx,r4,r16);}
}
template<unsigned W,class M>inline __attribute__((always_inline)) void store(const M&m,U addr,U value){
 audit_store(addr,W,value);
 if constexpr(W==1)m.aot_store8(addr,value);else if constexpr(W==2)m.aot_store16(addr,value);else m.aot_store32(addr,value);
}
inline __attribute__((always_inline)) void mark(Q Stats::*p){if(audit_window)++(stats.*p);}
inline __attribute__((always_inline)) psp::v1193::Lookup lookup(U pc){
 if(!enabled())return {};return registry.lookup(pc);
}
template<class C>inline void load_begin(const C&c){if(mode)binder.begin(c.gpr[29],c.gpr[4],c.gpr[7],c.gpr[5],c.gpr[6]);}
template<class C,class M>inline void load_finish(const C&c,const M&m){if(mode)binder.finish(m,c.gpr[29]+64u,c.gpr[16],c.gpr[18],c.gpr[17]);}
inline void write(FILE*f){
 std::fprintf(f,"PSP_SOURCE_BLOCK_V1218\nmode=%u bound=%llu decoder_calls=%llu decoder_ends=%llu stream_starts=%llu hash_mismatch=%llu decoded=%llu sampled=%llu post_count=%llu post_sampled=%llu stores=%llu context_digest=%016llx post_digest=%016llx store_digest=%016llx entries=%llu steps=%llu terminal=%llu word_mismatch=%llu pc_mismatch=%llu stack_refused=%llu table_refused=%llu target_mismatch=%llu budget_exit=%llu base_refused=%llu dense_peak_pages=%u dense_refused=%u\n",mode,
  (unsigned long long)binder.stats.bound,(unsigned long long)binder.stats.decoder_calls,(unsigned long long)binder.stats.decoder_ends,
  (unsigned long long)binder.stats.stream_starts,(unsigned long long)binder.stats.hash_mismatch,
  (unsigned long long)stats.decoded,(unsigned long long)stats.sampled,(unsigned long long)stats.post_count,(unsigned long long)stats.post_sampled,(unsigned long long)stats.stores,
  (unsigned long long)stats.context_digest,(unsigned long long)stats.post_digest,(unsigned long long)stats.store_digest,
  (unsigned long long)stats.entries,(unsigned long long)stats.steps,(unsigned long long)stats.terminal,(unsigned long long)stats.word_mismatch,(unsigned long long)stats.pc_mismatch,
  (unsigned long long)stats.stack_refused,(unsigned long long)stats.table_refused,(unsigned long long)stats.target_mismatch,(unsigned long long)stats.budget_exit,(unsigned long long)stats.base_refused,registry.stats.peak_pages,registry.stats.pool_refused);
}
}
