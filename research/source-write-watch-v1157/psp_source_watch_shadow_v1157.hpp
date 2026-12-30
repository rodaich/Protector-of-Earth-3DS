#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <algorithm>
namespace psp::v1157 {
struct Stats{std::uint64_t ranges{},bytes{},eligible{},eligible_bytes{},predicted{},predicted_bytes{},false_positive{},false_negative{},page_reads{},page_bytes{},exposed{},unchanged{},raw_exposed{},span394_exposed{},span403_exposed{},other_exposed{},range_hits{},range_hit_bytes{},range_positive{},range_positive_bytes{},range_negative{},range_mismatch{},range_misses{};};
// Audit only. No source comparison is skipped. The existing watch revokes
// pages permanently on any mutable pointer escape. The guest owner is stopped
// while this evaluates write state and source identity.
template<class Watch>class Shadow{
 std::array<std::uint8_t,Watch::page_count> known_{};
 std::array<std::uint32_t,Watch::page_count> epochs_{};std::uint32_t serial_{};
 struct RangeEntry{std::uint32_t a{},n{},token{};bool match{};};
 std::array<RangeEntry,4096> ranges_{};
 static std::size_t slot(std::uint32_t a,std::uint32_t n)noexcept{return ((a>>2)*0x9e3779b1u^n*0x85ebca6bu)&4095u;}
 std::uint32_t atlas_start_{};const void*owner_{};Stats stats_{};
 public:
 const Stats&stats()const noexcept{return stats_;}
 template<class M,class Atlas>void observe(M&m,Watch&w,const Atlas&atlas,std::uint32_t address,std::size_t n)noexcept{
  const auto a=address&0x1fffffffu,base=atlas.guest_region_begin(),end=atlas.guest_region_end();constexpr auto wb=Watch::begin+0x08000000u,we=wb+Watch::size;
  const auto*source=atlas.region_source(a,n);
  if(!source||!n||base<wb||end>we||a<base||std::uint64_t(a)+n>end)return;
  if(owner_!=&m||atlas_start_!=base){known_.fill(0);epochs_.fill(0);ranges_.fill(RangeEntry{});serial_=0;owner_=&m;atlas_start_=base;}
  ++stats_.ranges;stats_.bytes+=n;
  const auto first=(a-0x08000000u-Watch::page_base)>>12,last=(a+n-1-0x08000000u-Watch::page_base)>>12;
  bool eligible=true,predicted=true;std::uint32_t token=0;
  for(std::size_t i=first;i<=last;++i){
   auto status=w.take(i);if(status&2u){eligible=predicted=false;known_[i]=0;++stats_.exposed;const auto why=w.origin(i);if(why&1u)++stats_.raw_exposed;if(why&2u)++stats_.span394_exposed;if(why&4u)++stats_.span403_exposed;if(why&8u)++stats_.other_exposed;continue;}
   if((status&1u)||!epochs_[i]){
    if(serial_==0xffffffffu)eligible=false;
    else epochs_[i]=++serial_;
   }
   token=std::max(token,epochs_[i]);
   if((status&1u)||!known_[i]){
    const auto lo=std::max<std::uint32_t>(base,0x08000000u+Watch::page_base+4096u*static_cast<std::uint32_t>(i));
    const auto hi=std::min<std::uint32_t>(end,0x08000000u+Watch::page_base+4096u*static_cast<std::uint32_t>(i+1));
    const auto*live=m.raw_pointer(lo,hi-lo);const auto*original=atlas.region_source(lo,hi-lo);
    known_[i]=(live&&original&&!std::memcmp(live,original,hi-lo))?2:1;
    ++stats_.page_reads;stats_.page_bytes+=hi-lo;
   }else ++stats_.unchanged;
   if(known_[i]!=2)predicted=false;
  }
  const auto*live=m.raw_pointer(a,n);const bool exact=live&&!std::memcmp(live,source,n);
  // Independent range prediction can succeed even on a page containing
  // relocated metadata outside the actual draw. Never skip in this audit.
  if(eligible&&token&&n<=0xffffffffu){
   auto& e=ranges_[slot(a,static_cast<std::uint32_t>(n))];
   if(e.a==a&&e.n==n&&e.token==token){
    ++stats_.range_hits;stats_.range_hit_bytes+=n;
    if(e.match){++stats_.range_positive;stats_.range_positive_bytes+=n;}else ++stats_.range_negative;
    if(e.match!=exact)++stats_.range_mismatch;
   }else{++stats_.range_misses;e={a,static_cast<std::uint32_t>(n),token,exact};}
  }

  if(eligible){++stats_.eligible;stats_.eligible_bytes+=n;}
  if(predicted){++stats_.predicted;stats_.predicted_bytes+=n;if(!exact)++stats_.false_positive;}
  else if(exact)++stats_.false_negative;
 }
 void report(FILE*f)const noexcept{if(f)std::fprintf(f,"V1157 watch ranges=%llu bytes=%llu eligible=%llu eligible_bytes=%llu predicted=%llu predicted_bytes=%llu false_positive=%llu false_negative=%llu page_reads=%llu page_bytes=%llu exposed=%llu unchanged=%llu raw_exposed=%llu span394_exposed=%llu span403_exposed=%llu other_exposed=%llu range_hits=%llu range_hit_bytes=%llu range_positive=%llu range_positive_bytes=%llu range_negative=%llu range_mismatch=%llu range_misses=%llu\n",(unsigned long long)stats_.ranges,(unsigned long long)stats_.bytes,(unsigned long long)stats_.eligible,(unsigned long long)stats_.eligible_bytes,(unsigned long long)stats_.predicted,(unsigned long long)stats_.predicted_bytes,(unsigned long long)stats_.false_positive,(unsigned long long)stats_.false_negative,(unsigned long long)stats_.page_reads,(unsigned long long)stats_.page_bytes,(unsigned long long)stats_.exposed,(unsigned long long)stats_.unchanged,(unsigned long long)stats_.raw_exposed,(unsigned long long)stats_.span394_exposed,(unsigned long long)stats_.span403_exposed,(unsigned long long)stats_.other_exposed,(unsigned long long)stats_.range_hits,(unsigned long long)stats_.range_hit_bytes,(unsigned long long)stats_.range_positive,(unsigned long long)stats_.range_positive_bytes,(unsigned long long)stats_.range_negative,(unsigned long long)stats_.range_mismatch,(unsigned long long)stats_.range_misses);}
};
}
