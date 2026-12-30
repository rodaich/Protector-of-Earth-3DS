#pragma once
#include "psp_source_range_proof_v1159.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
namespace psp::v1168 {
// 32-byte exact coverage, 128 blocks per watched 4 KiB page.
// Dirty state invalidates the entire page; permanent exposure excludes it.
// Only owner while every guest writer is paused. No hash is an identity.
template<class Watch>class CoverageProof{
 using Bits=std::array<std::uint32_t,4>;
 std::array<Bits,Watch::page_count> coverage_{};
 const void* owner_{};std::uint32_t base_{};bool revoked_{};
 psp::v1159::Stats stats_{};std::uint64_t edge_compares_{},edge_bytes_{},dirty_pages_{},covered_pages_{};
 static constexpr std::uint32_t mask(unsigned lo,unsigned hi)noexcept{
  const auto l=lo?~0u<<lo:~0u;
  const auto h=hi==32u?~0u:((1u<<hi)-1u);return l&h;
 }
 static bool blocks(const Bits&v,unsigned lo,unsigned hi)noexcept{
  for(unsigned i=lo>>5;i<=((hi-1u)>>5);++i){const auto m=mask(i==(lo>>5)?lo&31u:0u,i==((hi-1u)>>5)?((hi-1u)&31u)+1u:32u);if((v[i]&m)!=m)return false;}
  return true;
 }
 static void mark(Bits&v,unsigned lo,unsigned hi)noexcept{
  if(lo>=hi)return;
  for(unsigned i=lo>>5;i<=((hi-1u)>>5);++i)v[i]|=mask(i==(lo>>5)?lo&31u:0u,i==((hi-1u)>>5)?((hi-1u)&31u)+1u:32u);
 }
 template<class F>static void pages(std::uint32_t a,std::size_t n,F&&f)noexcept{
  const auto lo=(a-Watch::page_base)>>12,hi=(a+n-1-Watch::page_base)>>12;
  for(std::size_t i=lo;i<=hi;++i){const auto b=Watch::page_base+static_cast<std::uint32_t>(i*4096u);
   const auto l=std::max<std::uint64_t>(a,b)-b,h=std::min<std::uint64_t>(std::uint64_t(a)+n,std::uint64_t(b)+4096u)-b;f(i,static_cast<unsigned>(l),static_cast<unsigned>(h));}
 }
 public:
 unsigned mode{};
 bool revoked()const noexcept{return revoked_;}
 const psp::v1159::Stats& stats()const noexcept{return stats_;}
 template<class M,class Atlas>psp::v1159::Selection select(const M&m,Watch&w,const Atlas&atlas,std::uint32_t address,std::size_t n,const std::uint8_t*candidate)noexcept{
  if(!mode||revoked_||!candidate||!n)return {candidate,false};
  const auto a=address&0x1fffffffu,b=atlas.guest_region_begin(),end=atlas.guest_region_end();
  constexpr auto wb=Watch::begin+0x08000000u,we=wb+Watch::size;
  if(b<wb||end>we||a<b||std::uint64_t(a)+n>end||atlas.region_source(a,n)!=candidate)return {candidate,false};
  if(owner_!=&m||base_!=b){owner_=&m;base_=b;for(auto&x:coverage_)x.fill(0);}
  ++stats_.ranges;stats_.bytes+=n;const auto offset=a-0x08000000u;
  bool tracked=true,covered=true;
  pages(offset,n,[&](auto i,unsigned lo,unsigned hi){
   const auto dirty=w.take(i);if(dirty){coverage_[i].fill(0);++dirty_pages_;}
   if(dirty&2u)tracked=false;
   if(!blocks(coverage_[i],lo>>5,(hi+31u)>>5))covered=false;else ++covered_pages_;
  });
  if(!tracked){++stats_.untracked;return {candidate,false};}
  auto exact=[&](){++stats_.owner_compares;stats_.owner_bytes+=n;const auto*p=m.raw_pointer(a,n);return p&&!std::memcmp(p,candidate,n);};
  if(covered){
   ++stats_.hits;++stats_.positive;stats_.positive_bytes+=n;
   if(mode==1u||(stats_.hits&63u)==1u){++stats_.audits;if(!exact()){++stats_.audit_fail;revoked_=true;return {nullptr,false};}}
   else {++stats_.trusted;stats_.trusted_bytes+=n;}
   return {candidate,mode==2u};
  }
  ++stats_.misses;if(!exact()){++stats_.negative;return {nullptr,false};}
  // Every fully included block is now exact.
  pages(offset,n,[&](auto i,unsigned lo,unsigned hi){mark(coverage_[i],(lo+31u)>>5,hi>>5);});
  // At most two sub-block edges: independently verify the whole block
  // after checking it is within both the immutable atlas and watch span.
  auto edge=[&](std::uint32_t x){
   if(x<b||std::uint64_t(x)+32u>end||x<wb||std::uint64_t(x)+32u>we)return;
   const auto po=x-0x08000000u-Watch::page_base,i=po>>12,j=(po&4095u)>>5;
   if(blocks(coverage_[i],j,j+1u))return;
   const auto*source=atlas.region_source(x,32u);const auto*live=m.raw_pointer(x,32u);
   if(!source||!live)return;++edge_compares_;edge_bytes_+=32u;
   if(!std::memcmp(source,live,32u))mark(coverage_[i],j,j+1u);
  };
  if(a&31u)edge(a&~31u);
  const auto last=static_cast<std::uint32_t>(std::uint64_t(a)+n);
  if(last&31u)edge(last&~31u);
  return {candidate,mode==2u};
 }
 void report(FILE*f)const noexcept{
  if(f)std::fprintf(f,"V1168 mode=%u revoked=%u ranges=%llu bytes=%llu untracked=%llu misses=%llu hits=%llu positive=%llu positive_bytes=%llu negative=%llu owner_compares=%llu owner_bytes=%llu audits=%llu audit_fail=%llu trusted=%llu trusted_bytes=%llu edge_compares=%llu edge_bytes=%llu dirty_pages=%llu covered_pages=%llu\n",mode,revoked_?1u:0u,(unsigned long long)stats_.ranges,(unsigned long long)stats_.bytes,(unsigned long long)stats_.untracked,(unsigned long long)stats_.misses,(unsigned long long)stats_.hits,(unsigned long long)stats_.positive,(unsigned long long)stats_.positive_bytes,(unsigned long long)stats_.negative,(unsigned long long)stats_.owner_compares,(unsigned long long)stats_.owner_bytes,(unsigned long long)stats_.audits,(unsigned long long)stats_.audit_fail,(unsigned long long)stats_.trusted,(unsigned long long)stats_.trusted_bytes,(unsigned long long)edge_compares_,(unsigned long long)edge_bytes_,(unsigned long long)dirty_pages_,(unsigned long long)covered_pages_);
 }
};
}
