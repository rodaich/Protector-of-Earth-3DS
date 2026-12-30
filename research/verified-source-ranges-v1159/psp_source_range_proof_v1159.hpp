#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <algorithm>
namespace psp::v1159 {
struct Selection{const std::uint8_t*source{};bool owner_exact{};};
struct Stats{std::uint64_t ranges{},bytes{},untracked{},misses{},hits{},positive{},positive_bytes{},negative{},owner_compares{},owner_bytes{},audits{},audit_fail{},trusted{},trusted_bytes{};};
template<class Watch,unsigned N=4096>class RangeProof{
 static_assert(N&&!(N&(N-1)));
 struct Entry{std::uint32_t a{},n{},token{};bool match{};};
 std::array<Entry,N>entries_{};std::array<std::uint32_t,Watch::page_count>epochs_{};
 std::uint32_t serial_{},base_{};const void*owner_{};Stats stats_{};
 bool revoked_{};
 static unsigned slot(std::uint32_t a,std::uint32_t n)noexcept{return ((a>>2)*0x9e3779b1u^n*0x85ebca6bu)&(N-1u);}
 void bind(const void*o,std::uint32_t b)noexcept{if(o!=owner_||b!=base_){owner_=o;base_=b;serial_=0;epochs_.fill(0);entries_.fill(Entry{});}}
 std::uint32_t token(Watch&w,std::uint32_t a,std::size_t n)noexcept{
  if(!n||a<Watch::begin||a-Watch::begin>=Watch::size||n>Watch::size-(a-Watch::begin))return 0;
  auto lo=(a-Watch::page_base)>>12,hi=(a+n-1-Watch::page_base)>>12;std::uint32_t t=0;
  for(std::size_t i=lo;i<=hi;++i){const auto dirty=w.take(i);if(dirty&2u)return 0;
   if((dirty&1u)||!epochs_[i]){if(serial_==0xffffffffu){revoked_=true;return 0;}epochs_[i]=++serial_;}
   t=std::max(t,epochs_[i]);}
  return t;
 }
 public:
 // 0: existing full parallel comparison. 1: independent exact audit of
 // every proof hit. 2: use deterministic watched epochs after validation.
 unsigned mode{};
 const Stats&stats()const noexcept{return stats_;}
 bool revoked()const noexcept{return revoked_;}
 template<class M,class Atlas>Selection select(const M&m,Watch&w,const Atlas&atlas,std::uint32_t address,std::size_t n,const std::uint8_t*candidate)noexcept{
  if(!mode||revoked_||!candidate||!n)return {candidate,false};
  const auto a=address&0x1fffffffu,b=atlas.guest_region_begin(),end=atlas.guest_region_end();
  constexpr auto wb=Watch::begin+0x08000000u,we=wb+Watch::size;
  // Only the same immutable atlas pointer, validated source mapping, and
  // watched guest interval. Other source banks remain full worker compares.
  if(b<wb||end>we||a<b||std::uint64_t(a)+n>end||atlas.region_source(a,n)!=candidate)return {candidate,false};
  ++stats_.ranges;stats_.bytes+=n;bind(&m,b);const auto t=token(w,a-0x08000000u,n);
  if(!t){++stats_.untracked;return {candidate,false};}
  auto&e=entries_[slot(a,static_cast<std::uint32_t>(n))];const bool hit=e.a==a&&e.n==n&&e.token==t;
  auto exact=[&](){++stats_.owner_compares;stats_.owner_bytes+=n;const auto*p=m.raw_pointer(a,n);return p&&!std::memcmp(p,candidate,n);};
  if(hit){
   ++stats_.hits;if(e.match){++stats_.positive;stats_.positive_bytes+=n;}else ++stats_.negative;
   // Audit mode always independently compares. Fast mode also retains a
   // sampled assertion, not a substitute for complete writer coverage.
   if(mode==1u||(stats_.hits&63u)==1u){++stats_.audits;const bool real=exact();if(real!=e.match){++stats_.audit_fail;revoked_=true;return {real?candidate:nullptr,real&&mode==2u};}
    return {real?candidate:nullptr,real&&mode==2u};}
   if(e.match){++stats_.trusted;stats_.trusted_bytes+=n;return {candidate,true};}
   return {nullptr,false};
  }
  ++stats_.misses;const bool real=exact();e={a,static_cast<std::uint32_t>(n),t,real};return {real?candidate:nullptr,real&&mode==2u};
 }
 void report(FILE*f)const noexcept{if(f)std::fprintf(f,"V1159 mode=%u revoked=%u ranges=%llu bytes=%llu untracked=%llu misses=%llu hits=%llu positive=%llu positive_bytes=%llu negative=%llu owner_compares=%llu owner_bytes=%llu audits=%llu audit_fail=%llu trusted=%llu trusted_bytes=%llu\n",mode,revoked_?1u:0u,(unsigned long long)stats_.ranges,(unsigned long long)stats_.bytes,(unsigned long long)stats_.untracked,(unsigned long long)stats_.misses,(unsigned long long)stats_.hits,(unsigned long long)stats_.positive,(unsigned long long)stats_.positive_bytes,(unsigned long long)stats_.negative,(unsigned long long)stats_.owner_compares,(unsigned long long)stats_.owner_bytes,(unsigned long long)stats_.audits,(unsigned long long)stats_.audit_fail,(unsigned long long)stats_.trusted,(unsigned long long)stats_.trusted_bytes);}
};
// Existing parallel snapshot API accepts a raw current-byte reader. With a
// complete owner proof, the immutable source itself is exactly the current
// original byte view for that stopped-writer interval. Other intervals read
// original live memory. This avoids a ReadSnapshot ABI or AOT header change.
template<class Memory,unsigned N=1024>class Context{
 struct Range{std::uint32_t a{},n{};const std::uint8_t*p{};};
 const Memory* memory_{};std::array<Range,N>ranges_{};unsigned count_{};bool valid_{};
 public:
 void begin(const Memory&m)noexcept{memory_=&m;count_=0;valid_=true;}
 void invalidate()noexcept{count_=0;valid_=false;}
 void add(std::uint32_t address,std::size_t n,const std::uint8_t*p)noexcept{
  const auto a=address&0x1fffffffu;
  if(!valid_||!p||!n||n>0xffffffffu||count_>=N||(count_&&std::uint64_t(ranges_[count_-1].a)+ranges_[count_-1].n>a)){valid_=false;count_=0;return;}
  ranges_[count_++]={a,static_cast<std::uint32_t>(n),p};
 }
 const std::uint8_t*raw(std::uint32_t address,std::size_t n)const noexcept{
  if(!memory_)return nullptr;const auto a=address&0x1fffffffu;
  if(valid_&&count_){auto it=std::upper_bound(ranges_.begin(),ranges_.begin()+count_,a,[](std::uint32_t x,const Range&r){return x<r.a;});
   if(it!=ranges_.begin()){--it;if(a>=it->a&&std::uint64_t(a-it->a)+n<=it->n)return it->p+(a-it->a);}}
  return memory_->raw_pointer(address,n);
 }
 static const std::uint8_t* callback(const void*o,std::uint32_t a,std::size_t n)noexcept{return static_cast<const Context*>(o)->raw(a,n);}
};
template<class M>inline Context<M> context;

}
