#pragma once
#include "psp_source_mesh_bank_v1132.hpp"
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <vector>
#include <algorithm>
namespace psp::v1142 {
struct Entry{psp::v1132::Key key;std::uint32_t n{},offset{},source_id{~0u};};
struct Stats{std::uint64_t observations{},map_hits{},confirmed{},base_changes{},queries{},candidates{},matched{},matched_bytes{},refused{},tokens{};std::size_t bytes{},records{};};
class Atlas{
 static constexpr std::size_t Limit=1024u*1024u,Header=120u,Record=48u;
 std::vector<std::uint8_t>data_;std::vector<Entry>map_;std::size_t span_at_{};std::uint32_t start_{},size_{};std::uint32_t candidate_{},candidate_id_{~0u};std::atomic<std::uint32_t>base_{0};
 // Render owner writes observations, snapshot owner writes query stats. Each
 // set is read only after both are drained. The confirmed base is atomic.
 Stats stats_{};
 const std::uint8_t* at(std::uint32_t offset)const noexcept{return data_.data()+span_at_+(offset-start_);}
 public:
 bool enabled{};
 bool load(const char*path,std::string_view boot,std::size_t budget){
  using namespace psp::v1132;if(boot.size()!=64||budget<Header||budget>Limit)return false;FILE*f=std::fopen(path,"rb");if(!f)return false;
  if(std::fseek(f,0,SEEK_END)!=0){std::fclose(f);return false;}auto sz=std::ftell(f);if(sz<static_cast<long>(Header)||std::size_t(sz)>budget||std::fseek(f,0,SEEK_SET)!=0){std::fclose(f);return false;}
  std::vector<std::uint8_t>d;try{d.resize(sz);}catch(...){std::fclose(f);return false;}bool rd=std::fread(d.data(),1,d.size(),f)==d.size();std::fclose(f);if(!rd||std::memcmp(d.data(),"P3ATLS42",8)||std::memcmp(d.data()+8,boot.data(),64)||u32(d.data()+84)!=d.size())return false;
  const auto start=u32(d.data()+72),size=u32(d.data()+76),n=u32(d.data()+80);const std::uint64_t bound=Header+std::uint64_t(n)*Record;
  if(!n||n>768||!size||bound+size!=d.size()||std::uint64_t(start)+size>0x100000000ull||d.size()+std::uint64_t(n)*sizeof(Entry)>budget)return false;
  std::vector<Entry>v;try{v.reserve(n);}catch(...){return false;}
  for(unsigned i=0;i<n;++i){const auto*p=d.data()+Header+Record*i;Entry e{{u32(p),u32(p+4),u32(p+8),u32(p+12),u32(p+16),u32(p+20),u32(p+24),u32(p+28)},u32(p+32),u32(p+36)};
   if(!e.n||e.offset<start||std::uint64_t(e.offset-start)+e.n>size||std::uint64_t(e.key.n)*e.key.stride!=e.n||fnv(1469598103934665603ull,d.data()+bound+(e.offset-start),e.n)!=u64(p+40))return false;v.push_back(e);}
  std::sort(v.begin(),v.end(),[](const Entry&a,const Entry&b){return a.key<b.key;});data_=std::move(d);map_=std::move(v);span_at_=bound;start_=start;size_=size;stats_.bytes=data_.size()+map_.capacity()*sizeof(Entry);stats_.records=map_.size();enabled=true;return true;
 }
 // Both original source banks are immutable for the entire process.
 // Bind descriptor + exact raw match once, then pointer identity proves
 // the same source bytes when the snapshot worker returns this region.
 unsigned bind_bank(const psp::v1132::Bank&bank)noexcept{
  if(!enabled)return 0;unsigned n=0;for(auto&e:map_){e.source_id=~0u;for(unsigned i=0;i<bank.source_count();++i){auto*r=bank.source_record(i);if(r&&r->key==e.key&&r->raw_n==e.n&&!std::memcmp(at(e.offset),bank.source_raw(*r),e.n)){e.source_id=i;++n;break;}}}return n;
 }
 const psp::v1132::Record* find_exact_record(const psp::v1132::Key&key,const std::uint8_t*raw,std::size_t n,const psp::v1132::Bank&bank)const noexcept{
  if(!enabled||!raw||!n)return nullptr;const auto a=reinterpret_cast<std::uintptr_t>(raw),b=reinterpret_cast<std::uintptr_t>(data_.data()+span_at_);
  if(a<b||a-b>=size_||n>size_-(a-b))return nullptr;const auto off=start_+static_cast<std::uint32_t>(a-b);
  auto it=std::lower_bound(map_.begin(),map_.end(),key,[](const Entry&e,const psp::v1132::Key&k){return e.key<k;});
  for(;it!=map_.end()&&it->key==key;++it)if(it->offset==off&&it->n==n&&it->source_id!=~0u)return bank.source_record(it->source_id);
  return nullptr;
 }
 const Stats&stats()const noexcept{return stats_;}
 std::uint32_t confirmed_base()const noexcept{return base_.load(std::memory_order_acquire);}
 std::uint32_t guest_region_begin()const noexcept{const auto b=confirmed_base();return b?b+start_:0;}
 std::uint32_t guest_region_end()const noexcept{const auto a=guest_region_begin();return a?a+size_:0;}
 const std::uint8_t* region_source(std::uint32_t a,std::size_t n)const noexcept{
    const auto b=confirmed_base(),c=a&0x1fffffffu;
    if(!enabled||!b||!n||c<b||c-b<start_||std::uint64_t(c-b-start_)+n>size_)return nullptr;return at(c-b-start_+start_);
 }

 void observe(const psp::v1132::Record&r,std::uint32_t addr,const psp::v1132::Bank&bank)noexcept{
  if(!enabled)return;++stats_.observations;const auto live=addr&0x1fffffffu;
  auto it=std::lower_bound(map_.begin(),map_.end(),r.key,[](const Entry&a,const psp::v1132::Key&b){return a.key<b;});
  for(;it!=map_.end()&&it->key==r.key;++it){if(it->n!=r.raw_n||(it->source_id!=bank.source_index(r)&&std::memcmp(at(it->offset),bank.source_raw(r),r.raw_n)))continue;
   if(live<it->offset)continue;const auto base=live-it->offset;
   if(base<0x08000000u||std::uint64_t(base)+start_+size_>0x0c000000ull)continue;++stats_.map_hits;
   const auto id=static_cast<unsigned>(it-map_.begin());if(candidate_!=base){if(candidate_)++stats_.base_changes;candidate_=base;candidate_id_=id;base_.store(0,std::memory_order_release);}
   else if(candidate_id_!=id&&base_.load(std::memory_order_relaxed)!=base){base_.store(base,std::memory_order_release);++stats_.confirmed;}return;
  }
 }
 // Immutable pointer candidate only; comparison belongs to the paused
 // guest owner's copy workers. Never publish without exact verification.
 const std::uint8_t* candidate(std::uint32_t a,std::size_t n)noexcept{
  if(!enabled||!n)return nullptr;++stats_.queries;const auto b=base_.load(std::memory_order_acquire),c=a&0x1fffffffu;
  if(!b||c<b||c-b<start_||std::uint64_t(c-b-start_)+n>size_)return nullptr;++stats_.candidates;
  return at(c-b);
 }
 template<class M>const std::uint8_t* resolve(const M&m,std::uint32_t a,std::size_t n)noexcept{
  const auto*src=candidate(a,n);if(!src)return nullptr;
  const auto*live=m.raw_pointer(a,n);if(live&&!std::memcmp(live,src,n)){++stats_.matched;stats_.matched_bytes+=n;return src;}++stats_.refused;return nullptr;
 }
 // Only immutable atlas region bytes. A raw pointer into this region
 // can come from a successfully matched snapshot, never mutable guest RAM.
 std::uint64_t token(const std::uint8_t*p,std::size_t n)noexcept{
  if(!enabled||!p||!n)return 0;const auto a=reinterpret_cast<std::uintptr_t>(p),b=reinterpret_cast<std::uintptr_t>(data_.data()+span_at_);
  if(a<b||a-b>=size_||n>size_-(a-b))return 0;++stats_.tokens;return 0x8000000000000000ull|static_cast<std::uint64_t>(a);
 }
 void report(FILE*f)const noexcept{if(f)std::fprintf(f,"V1142 records=%zu bytes=%zu observations=%llu map_hits=%llu confirmed=%llu base_changes=%llu queries=%llu candidates=%llu matched=%llu matched_bytes=%llu refused=%llu tokens=%llu\n",stats_.records,stats_.bytes,(unsigned long long)stats_.observations,(unsigned long long)stats_.map_hits,(unsigned long long)stats_.confirmed,(unsigned long long)stats_.base_changes,(unsigned long long)stats_.queries,(unsigned long long)stats_.candidates,(unsigned long long)stats_.matched,(unsigned long long)stats_.matched_bytes,(unsigned long long)stats_.refused,(unsigned long long)stats_.tokens);}
};
inline Atlas atlas;
}
