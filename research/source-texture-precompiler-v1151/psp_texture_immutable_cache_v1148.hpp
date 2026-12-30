#pragma once
#include "psp_native_tex_v32.hpp"
#include <atomic>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
#include <array>
// Bounded supplemental immutable cache. This never replaces source-builder
// banks or original guest data; no eviction or mutable pointer is exposed.
// Existing parallel snapshot workers must verify every live byte before use.
namespace psp::v1148 {
using Key=ben10::v32::Key;
struct Stats{std::size_t capacity{},used{};unsigned records{};std::uint64_t observe{},admitted{},duplicate{},refused{},queries{},candidates{},tokens{};};
class Cache {
 static constexpr unsigned N=128,Pages=16384,Base=0x08000000u,End=0x0c000000u;
 struct Item{Key key{};std::uint32_t size{},offset{};std::atomic<std::uint32_t> address{0};};
 std::array<Item,N> items_{};std::unique_ptr<std::uint8_t[]> data_;
 std::unique_ptr<std::atomic<std::uint32_t>[]>pages_;
 unsigned count_{};std::size_t capacity_{},used_{};Stats stats_{};
 static std::uint32_t canon(std::uint32_t a)noexcept{return a&0x1fffffffu;}
 void publish(unsigned id,std::uint32_t c)noexcept{
  auto&r=items_[id];r.address.store(c,std::memory_order_release);for(auto p=(c-Base)>>12;p<=((c-Base+r.size-1u)>>12);++p)pages_[p].store(id+1,std::memory_order_release);
 }
 public:
 bool enabled()const noexcept{return data_!=nullptr;}
 const Stats&stats()const noexcept{return stats_;}
 std::size_t reserved()const noexcept{return capacity_+Pages*sizeof(std::atomic<std::uint32_t>);}
 bool init(std::size_t budget){
  if(enabled()||budget<256u*1024u+Pages*sizeof(std::atomic<std::uint32_t>)||budget>2u*1024u*1024u)return false;
  const auto n=budget-Pages*sizeof(std::atomic<std::uint32_t>);
  std::unique_ptr<std::uint8_t[]> data(new(std::nothrow)std::uint8_t[n]);
  std::unique_ptr<std::atomic<std::uint32_t>[]>pages(new(std::nothrow)std::atomic<std::uint32_t>[Pages]{});
  if(!data||!pages)return false;data_=std::move(data);pages_=std::move(pages);capacity_=n;stats_.capacity=n;return true;
 }
 // Render owner only, using a sealed original raw texture view. Stable means
 // at least two existing exact identity checks; no synthetic observation count.
 void observe(const Key&key,std::uint32_t a,const std::uint8_t*raw,std::size_t size,unsigned stable)noexcept{
  if(!enabled()||!raw||size<4096u||size>256u*1024u||stable<2u)return;const auto c=canon(a);
  if(c<Base||std::uint64_t(c)+size>End)return;++stats_.observe;
  const auto prev=pages_[(c-Base)>>12].load(std::memory_order_acquire);
  if(prev&&prev<=count_){auto&r=items_[prev-1];if(r.key==key&&r.address.load(std::memory_order_relaxed)==c&&r.size==size){++stats_.duplicate;return;}}
  for(unsigned i=0;i<count_;++i){auto&r=items_[i];if(r.key==key&&r.size==size){
   // Even an unlikely descriptor/hash collision cannot produce incorrect
   // output, because a remapped candidate is rechecked against live bytes.
   publish(i,c);++stats_.duplicate;return;}}
  if(count_>=N||size>capacity_-used_){++stats_.refused;return;}
  auto id=count_++;auto&r=items_[id];r.key=key;r.size=static_cast<std::uint32_t>(size);r.offset=static_cast<std::uint32_t>(used_);
  std::memcpy(data_.get()+used_,raw,size);used_+=size;stats_.used=used_;stats_.records=count_;++stats_.admitted;publish(id,c);
 }
 // Guest/snapshot owner only. Immutable record published by a release store,
 // reader validates range bounds then worker checks current original bytes.
 const std::uint8_t* candidate(std::uint32_t a,std::size_t n)noexcept{
  if(!enabled()||!n)return nullptr;++stats_.queries;const auto c=canon(a);if(c<Base||std::uint64_t(c)+n>End)return nullptr;
  const auto id=pages_[(c-Base)>>12].load(std::memory_order_acquire);if(!id||id>N)return nullptr;const auto&r=items_[id-1];const auto start=r.address.load(std::memory_order_acquire);
  if(!start||c<start||std::uint64_t(c-start)+n>r.size)return nullptr;++stats_.candidates;return data_.get()+r.offset+(c-start);
 }
 // Immutable arena is allocated once and never overwritten. Token is a
 // pointer to bytes, not guest address; palette/key checked by texture cache.
 std::uint64_t token(const std::uint8_t*p,std::size_t n)noexcept{
  if(!enabled()||!p||!n)return 0;auto a=reinterpret_cast<std::uintptr_t>(p),b=reinterpret_cast<std::uintptr_t>(data_.get());if(a<b||a-b>=used_||n>used_-(a-b))return 0;
  ++stats_.tokens;return 0x8000000000000000ull|static_cast<std::uint64_t>(a);
 }
 void report(FILE*f)const noexcept{if(f)std::fprintf(f,"V1148 records=%u capacity=%zu used=%zu observe=%llu admitted=%llu duplicates=%llu refused=%llu queries=%llu candidates=%llu tokens=%llu\n",stats_.records,stats_.capacity,stats_.used,(unsigned long long)stats_.observe,(unsigned long long)stats_.admitted,(unsigned long long)stats_.duplicate,(unsigned long long)stats_.refused,(unsigned long long)stats_.queries,(unsigned long long)stats_.candidates,(unsigned long long)stats_.tokens);}
};
inline Cache cache;
}
