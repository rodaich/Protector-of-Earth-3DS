#pragma once
#include "psp_source_mesh_bank_v1132.hpp"
#include "psp_source_atlas_v1142.hpp"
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
 if(auto*source=psp::v1142::atlas.resolve(m,a,n)){++stats.matches;stats.matched_bytes+=n;if(mode==2u)stats.skipped_bytes+=n;return source;}
 return nullptr;
}
template<class Plan,class M,class Copy>bool seal(Plan&p,const M&m,Copy&&copy){
 if(!mode||revoked.load(std::memory_order_relaxed))return p.seal(true,copy);++stats.plans;
 const bool ok=p.seal_source1140(true,mode==2u,copy,[&](auto a,auto n){return resolve(m,a,n);});
 if(ok&&mode==1u){const auto result=p.audit_atlas943();stats.audits+=result.first;stats.mismatch+=result.second;if(result.second)revoked.store(true);}
 return ok;
}
inline void report(FILE*f)noexcept{if(f)std::fprintf(f,"V1140 mode=%u plans=%llu ranges=%llu candidates=%llu checked_bytes=%llu matches=%llu matched_bytes=%llu skipped_bytes=%llu audits=%llu mismatch=%llu revoked=%u\n",mode,(unsigned long long)stats.plans,(unsigned long long)stats.ranges,(unsigned long long)stats.candidates,(unsigned long long)stats.checked_bytes,(unsigned long long)stats.matches,(unsigned long long)stats.matched_bytes,(unsigned long long)stats.skipped_bytes,(unsigned long long)stats.audits,(unsigned long long)stats.mismatch,revoked.load()?1u:0u);}
}
