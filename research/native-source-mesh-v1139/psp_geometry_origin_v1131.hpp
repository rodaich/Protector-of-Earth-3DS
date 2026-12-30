#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
#include <atomic>
#include <limits>
#include <utility>
namespace psp::v1131 {
// Opt-in owner-local diagnostic, no game assets in source. Draw path continues
// unchanged. Captures a bounded exact raw vertex/index identity, not pictures.
struct Shape{std::uint32_t vt{},stride{},n{},count{},prim{},lo{},isize{},weights{},morphs{};};
struct Entry{Shape shape{};std::uint64_t hash{},occurrences{};std::vector<std::uint8_t> vertex,index;};
inline std::uint64_t hash_bytes(std::uint64_t h,const std::uint8_t*p,std::size_t n)noexcept{for(std::size_t i=0;i<n;++i){h^=p[i];h*=1099511628211ull;}return h;}
inline bool eq(const Shape&a,const Shape&b)noexcept{return a.vt==b.vt&&a.stride==b.stride&&a.n==b.n&&a.count==b.count&&a.prim==b.prim&&a.lo==b.lo&&a.isize==b.isize&&a.weights==b.weights&&a.morphs==b.morphs;}
class Capture{
 static constexpr std::size_t Budget=2u*1024*1024,MaxRecords=768,MaxRecord=128u*1024;
 std::vector<Entry> entries_;std::size_t used_{};std::uint64_t observed_{},invalid_{},overflow_{},exceptions_{};
 static bool u32(FILE*f,std::uint32_t v)noexcept{std::uint8_t x[4]{std::uint8_t(v),std::uint8_t(v>>8),std::uint8_t(v>>16),std::uint8_t(v>>24)};return std::fwrite(x,1,4,f)==4;}
 static bool u64(FILE*f,std::uint64_t v)noexcept{return u32(f,std::uint32_t(v))&&u32(f,std::uint32_t(v>>32));}
 public:
 std::atomic<bool> armed{false};std::atomic<std::uint32_t> frame{0};
 bool active()const noexcept{auto v=frame.load(std::memory_order_relaxed);return armed.load(std::memory_order_relaxed)&&v>=12960u&&v<14160u;}
 void observe(const Shape&s,const std::uint8_t*v,std::size_t vn,const std::uint8_t*i,std::size_t in)noexcept{
  if(!active())return;++observed_;
  if(!v||!vn||vn>MaxRecord||in>MaxRecord||vn+in>MaxRecord||(!i&&in)||!s.stride||!s.n||s.morphs!=1u||std::uint64_t(s.n)*s.stride!=vn||std::uint64_t(s.count)*s.isize!=in){++invalid_;return;}
  const auto key=hash_bytes(hash_bytes(1469598103934665603ull,v,vn),i,in);
  for(auto&e:entries_)if(e.hash==key&&eq(e.shape,s)&&e.vertex.size()==vn&&e.index.size()==in&&!std::memcmp(e.vertex.data(),v,vn)&&(!in||!std::memcmp(e.index.data(),i,in))){++e.occurrences;return;}
  if(entries_.size()>=MaxRecords||used_+vn+in>Budget){++overflow_;return;}
  try{Entry e;e.shape=s;e.hash=key;e.occurrences=1;e.vertex.assign(v,v+vn);if(in)e.index.assign(i,i+in);entries_.push_back(std::move(e));used_+=vn+in;}catch(...){++exceptions_;}
 }
 bool dump(const char*path)noexcept{
  armed.store(false,std::memory_order_relaxed);FILE*f=std::fopen(path,"wb");if(!f)return false;
  bool ok=std::fwrite("P3GEO131",1,8,f)==8&&u32(f,static_cast<std::uint32_t>(entries_.size()))&&u64(f,observed_)&&u64(f,invalid_)&&u64(f,overflow_)&&u64(f,exceptions_)&&u64(f,used_);
  for(const auto&e:entries_){const auto&s=e.shape;for(auto v:{s.vt,s.stride,s.n,s.count,s.prim,s.lo,s.isize,s.weights,s.morphs,static_cast<std::uint32_t>(e.vertex.size()),static_cast<std::uint32_t>(e.index.size())})ok=ok&&u32(f,v);
   ok=ok&&u64(f,e.occurrences)&&u64(f,e.hash)&&std::fwrite(e.vertex.data(),1,e.vertex.size(),f)==e.vertex.size()&&(!e.index.size()||std::fwrite(e.index.data(),1,e.index.size(),f)==e.index.size());}
  return std::fclose(f)==0&&ok;
 }
};
inline Capture capture;
}
