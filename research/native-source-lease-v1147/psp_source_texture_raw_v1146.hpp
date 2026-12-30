#pragma once
#include "psp_native_tex_v32.hpp"
#include "psp_source_mesh_bank_v1132.hpp"
#include <atomic>
#include <memory>
#include <new>
#include <vector>
namespace psp::v1146 {
using Key=ben10::v32::Key;
struct Record{Key key{};std::uint32_t size{},at{};};
struct Stats{std::size_t records{},bytes{};std::uint64_t observe{},key_matches{},relocations{},queries{},candidates{},token_hits{};};
class Bank{
 static constexpr std::size_t Limit=2u<<20,Header=80u,Rec=88u,Pages=16384;
 static constexpr std::uint32_t Base=0x08000000u,End=0x0c000000u;
 std::vector<std::uint8_t>data_;std::vector<Record>records_;
 std::unique_ptr<std::atomic<std::uint32_t>[]>index_,addresses_;
 Stats stats_{};bool enabled_{};
 static std::uint32_t canon(std::uint32_t a)noexcept{return a&0x1fffffffu;}
 const std::uint8_t* raw(const Record&r)const noexcept{return data_.data()+r.at;}
 public:
 bool enabled()const noexcept{return enabled_;}
 const Stats&stats()const noexcept{return stats_;}
 bool load(const char*path,std::string_view boot,std::size_t budget){
  using namespace psp::v1132;if(enabled_||boot.size()!=64||budget<Header+Pages*sizeof(std::atomic<std::uint32_t>)||budget>Limit)return false;
  auto*f=std::fopen(path,"rb");if(!f)return false;if(std::fseek(f,0,SEEK_END)){std::fclose(f);return false;}
  const auto sz=std::ftell(f);if(sz<static_cast<long>(Header)||std::size_t(sz)>budget||std::fseek(f,0,SEEK_SET)){std::fclose(f);return false;}
  std::vector<std::uint8_t>d;try{d.resize(sz);}catch(...){std::fclose(f);return false;}
  bool ok=std::fread(d.data(),1,d.size(),f)==d.size();std::fclose(f);if(!ok||std::memcmp(d.data(),"P3TXRW46",8)||std::memcmp(d.data()+8,boot.data(),64)||u32(d.data()+76)!=d.size())return false;
  const auto n=u32(d.data()+72);if(!n||n>768||d.size()+std::uint64_t(n)*sizeof(Record)+(Pages+n)*sizeof(std::atomic<std::uint32_t>)>budget)return false;
  std::vector<Record>records;try{records.reserve(n);}catch(...){return false;}
  std::size_t at=Header;
  for(unsigned i=0;i<n;++i){if(d.size()-at<Rec)return false;const auto*p=d.data()+at;Record r;for(unsigned j=0;j<9;++j)r.key[j]=u64(p+8u*j);r.size=u32(p+72);r.at=static_cast<std::uint32_t>(at+Rec);
   if(!ben10::v32::valid(r.key)||r.key[1]<4||r.key[1]>5||r.key[2]!=3||!r.size||r.size>512u*512u||std::uint64_t(r.at)+r.size>d.size()||
      (!records.empty()&&!(records.back().key<r.key))||fnv(1469598103934665603ull,d.data()+r.at,r.size)!=u64(p+80))return false;
   records.push_back(r);at=r.at+r.size;}
  if(at!=d.size())return false;
  std::unique_ptr<std::atomic<std::uint32_t>[]> idx(new(std::nothrow)std::atomic<std::uint32_t>[Pages]{}),addrs(new(std::nothrow)std::atomic<std::uint32_t>[n]{});
  if(!idx||!addrs)return false;
  data_=std::move(d);records_=std::move(records);index_=std::move(idx);addresses_=std::move(addrs);
  stats_.bytes=data_.size()+records_.capacity()*sizeof(Record)+(Pages+n)*sizeof(std::atomic<std::uint32_t>);stats_.records=n;enabled_=true;return true;
 }
 // GPU owner only. Original GE hash/descriptor selects a candidate. It is
 // never authority for bytes: each paused snapshot worker verifies its full
 // assigned range before the external pointer is valid.
 void observe(const Key&key,std::uint32_t a,std::size_t n)noexcept{
  if(!enabled_||!n)return;const auto c=canon(a);if(c<Base||std::uint64_t(c)+n>End)return;++stats_.observe;
  const auto page=(c-Base)>>12;const auto prev=index_[page].load(std::memory_order_acquire);
  if(prev&&prev<=records_.size()&&addresses_[prev-1].load(std::memory_order_acquire)==c&&records_[prev-1].key==key&&records_[prev-1].size==n){++stats_.key_matches;return;}
  auto it=std::lower_bound(records_.begin(),records_.end(),key,[](const Record&r,const Key&k){return r.key<k;});
  if(it==records_.end()||it->key!=key||it->size!=n)return;++stats_.key_matches;const auto id=static_cast<unsigned>(it-records_.begin());
  const auto old=addresses_[id].load(std::memory_order_relaxed);if(old!=c)++stats_.relocations;addresses_[id].store(c,std::memory_order_release);
  for(auto p=page;p<=((c-Base+n-1u)>>12);++p)index_[p].store(id+1u,std::memory_order_release);
 }
 // Snapshot owner only; stale index entries are harmless because the complete
 // original live bytes must still compare equal before they are published.
 const std::uint8_t* candidate(std::uint32_t a,std::size_t n)noexcept{
  if(!enabled_||!n)return nullptr;++stats_.queries;const auto c=canon(a);if(c<Base||std::uint64_t(c)+n>End)return nullptr;
  const auto i=index_[(c-Base)>>12].load(std::memory_order_acquire);if(!i||i>records_.size())return nullptr;const auto start=addresses_[i-1].load(std::memory_order_acquire);const auto&r=records_[i-1];
  if(!start||c<start||std::uint64_t(c-start)+n>r.size)return nullptr;++stats_.candidates;return raw(r)+(c-start);
 }
 // GPU owner only. A live snapshot external pointer can only point into this
 // immutable, process-lifetime buffer after the source comparison succeeded.
 // Existing texture cache compares key and palette as before; pointer identity
 // is a safe optional token for the exact same bytes, never guest address.
 std::uint64_t token(const std::uint8_t*p,std::size_t n)noexcept{
  if(!enabled_||!p||!n)return 0;auto a=reinterpret_cast<std::uintptr_t>(p),b=reinterpret_cast<std::uintptr_t>(data_.data());
  if(a<b||a-b>=data_.size()||n>data_.size()-(a-b))return 0;++stats_.token_hits;return 0x8000000000000000ull|static_cast<std::uint64_t>(a);
 }
 void report(FILE*f)const noexcept{if(f)std::fprintf(f,"V1146 records=%zu bytes=%zu observe=%llu key_matches=%llu relocations=%llu queries=%llu candidates=%llu tokens=%llu\n",stats_.records,stats_.bytes,(unsigned long long)stats_.observe,(unsigned long long)stats_.key_matches,(unsigned long long)stats_.relocations,(unsigned long long)stats_.queries,(unsigned long long)stats_.candidates,(unsigned long long)stats_.token_hits);}
};
inline Bank bank;
}
