#pragma once
#include "psp_source_mesh_bank_v1132.hpp"
#include "psp_source_atlas_v1142.hpp"
#include "psp_source_texture_raw_v1146.hpp"
#include <atomic>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace psp::v1140 {
// Fixed, immutable process-lifetime source bank only. Never enable with shard
// replacement. Owner compares exact live guest bytes before external binding.
inline unsigned mode{};inline std::atomic<bool>revoked{false};
inline std::array<std::atomic<std::uint32_t>,768> guest{};
inline std::array<unsigned,32> resident_ids{};inline unsigned resident_count{};
inline void initialize()noexcept{resident_count=0;for(unsigned i=0;i<psp::v1132::bank.source_count()&&resident_count<resident_ids.size();++i)if(const auto*r=psp::v1132::bank.source_record(i);r&&r->resident_offset!=~0u)resident_ids[resident_count++]=i;}
struct Stats{std::uint64_t plans{},ranges{},candidates{},checked_bytes{},matches{},matched_bytes{},skipped_bytes{},audits{},mismatch{};};inline Stats stats{};
inline std::uint32_t canon(std::uint32_t a)noexcept{return a&0x1fffffffu;}
inline void observe(const psp::v1132::Record&r,std::uint32_t addr)noexcept{
 if(!mode||revoked.load(std::memory_order_relaxed))return;
 if(psp::v1142::atlas.enabled)psp::v1142::atlas.observe(r,addr,psp::v1132::bank);
 if(r.resident_offset==~0u)return;
 const auto id=psp::v1132::bank.source_index(r);const auto a=canon(addr);
 if(id<guest.size()&&a>=0x08000000u&&std::uint64_t(a)+r.raw_n<=0x0c000000ull)guest[id].store(a,std::memory_order_release);
}
template<class M>const std::uint8_t* resolve(const M&m,std::uint32_t a,std::size_t n)noexcept{
 ++stats.ranges;if(!mode||revoked.load(std::memory_order_relaxed)||!n)return nullptr;const auto c=canon(a);
 for(unsigned j=0;j<resident_count;++j){const auto i=resident_ids[j];const auto base=guest[i].load(std::memory_order_acquire);if(!base||c<base)continue;const auto*r=psp::v1132::bank.source_record(i);if(!r||r->resident_offset==~0u||std::uint64_t(c-base)+n>r->raw_n)continue;++stats.candidates;
  const auto*live=m.raw_pointer(a,n);if(!live)continue;const auto*source=psp::v1132::bank.source_raw(*r)+(c-base);stats.checked_bytes+=n;
  if(!std::memcmp(live,source,n)){++stats.matches;stats.matched_bytes+=n;if(mode==2u)stats.skipped_bytes+=n;return source;}
 }
 if(auto*source=psp::v1146::bank.candidate(a,n)){const auto*live=m.raw_pointer(a,n);if(live&&!std::memcmp(live,source,n)){++stats.matches;stats.matched_bytes+=n;if(mode==2u)stats.skipped_bytes+=n;return source;}}
 if(auto*source=psp::v1142::atlas.resolve(m,a,n)){++stats.matches;stats.matched_bytes+=n;if(mode==2u)stats.skipped_bytes+=n;return source;}
 return nullptr;
}
template<class Plan,class M,class Copy>bool seal(Plan&p,const M&m,Copy&&copy){
 if(!mode||revoked.load(std::memory_order_relaxed))return p.seal(true,copy);++stats.plans;
 const bool ok=p.seal_source1140(true,mode==2u,copy,[&](auto a,auto n){return resolve(m,a,n);});
 if(ok&&mode==1u){const auto result=p.audit_atlas943();stats.audits+=result.first;stats.mismatch+=result.second;if(result.second)revoked.store(true);}
 return ok;
}
// V1145 covers the actual large V441 parallel snapshot route. The owner
// only selects immutable candidates. The existing disjoint slice workers
// compare live original bytes and join; a failed candidate is fully copied.
struct ParallelStats{std::uint64_t plans{},ranges{},candidates{},matches{},matched_bytes{},failed{},failed_bytes{},skipped_bytes{},fallback_bytes{},audits{},mismatch{};};
inline ParallelStats parallel{};
inline const std::uint8_t* candidate1145(std::uint32_t a,std::size_t n)noexcept{
 if(!mode||revoked.load(std::memory_order_relaxed)||!n)return nullptr;const auto c=canon(a);
 for(unsigned j=0;j<resident_count;++j){const auto i=resident_ids[j];const auto base=guest[i].load(std::memory_order_acquire);if(!base||c<base)continue;const auto*r=psp::v1132::bank.source_record(i);
  if(r&&r->resident_offset!=~0u&&std::uint64_t(c-base)+n<=r->raw_n)return psp::v1132::bank.source_raw(*r)+(c-base);}
 if(auto*t=psp::v1146::bank.candidate(a,n))return t;
 return psp::v1142::atlas.candidate(a,n);
}
template<class Plan,class M>bool select1145(Plan&p,const M&m)noexcept{
 if(!mode||revoked.load(std::memory_order_relaxed))return false;++parallel.plans;
 p.select_parallel_atlas944(mode==2u,&m,[](const void*o,std::uint32_t a,std::size_t n)->const std::uint8_t*{return static_cast<const M*>(o)->raw_pointer(a,n);},[](auto a,auto n){++parallel.ranges;auto*q=candidate1145(a,n);if(q)++parallel.candidates;return q;});
 return true;
}
template<class Plan,class Reader>bool finish1145(Plan&p,Reader&&reader){
 const auto z=p.finalize_parallel_atlas944(reader);parallel.matches+=z.matches;parallel.matched_bytes+=z.matched_bytes;parallel.failed+=z.failed;parallel.failed_bytes+=z.failed_bytes;parallel.skipped_bytes+=z.skipped_bytes;parallel.fallback_bytes+=z.fallback_bytes;if(!z.ok)revoked.store(true);return z.ok;
}
template<class Plan>void audit1145(Plan&p)noexcept{if(mode==1u){auto z=p.audit_atlas943();parallel.audits+=z.first;parallel.mismatch+=z.second;if(z.second)revoked.store(true);}}
inline void report1145(FILE*f)noexcept{if(f)std::fprintf(f,"V1145 plans=%llu ranges=%llu candidates=%llu matches=%llu matched_bytes=%llu failed=%llu failed_bytes=%llu skipped_bytes=%llu fallback_bytes=%llu audits=%llu mismatch=%llu\n",(unsigned long long)parallel.plans,(unsigned long long)parallel.ranges,(unsigned long long)parallel.candidates,(unsigned long long)parallel.matches,(unsigned long long)parallel.matched_bytes,(unsigned long long)parallel.failed,(unsigned long long)parallel.failed_bytes,(unsigned long long)parallel.skipped_bytes,(unsigned long long)parallel.fallback_bytes,(unsigned long long)parallel.audits,(unsigned long long)parallel.mismatch);}
inline void report(FILE*f)noexcept{if(f)std::fprintf(f,"V1140 mode=%u plans=%llu ranges=%llu candidates=%llu checked_bytes=%llu matches=%llu matched_bytes=%llu skipped_bytes=%llu audits=%llu mismatch=%llu revoked=%u\n",mode,(unsigned long long)stats.plans,(unsigned long long)stats.ranges,(unsigned long long)stats.candidates,(unsigned long long)stats.checked_bytes,(unsigned long long)stats.matches,(unsigned long long)stats.matched_bytes,(unsigned long long)stats.skipped_bytes,(unsigned long long)stats.audits,(unsigned long long)stats.mismatch,revoked.load()?1u:0u);}
}
