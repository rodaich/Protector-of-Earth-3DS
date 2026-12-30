#include "psp_ge_read_snapshot_v113.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
using S=psp::v113::ReadSnapshot;
constexpr std::uint32_t base=0x08000000u;
struct Proof{const std::uint8_t*source;bool owner_exact;};
struct Data{
 std::array<std::uint8_t,4096> live{},immutable{};
 mutable unsigned raw_calls{};
 static const std::uint8_t*raw(const void*o,std::uint32_t a,std::size_t n){
  auto&d=*static_cast<const Data*>(o);++d.raw_calls;
  return a>=base&&std::uint64_t(a-base)+n<=d.live.size()?d.live.data()+a-base:nullptr;
 }
};
int main(){
 unsigned checks=0;
 for(bool use:{false,true})for(bool revoked:{false,true})for(bool indexed:{false,true}){
  Data d;for(unsigned i=0;i<d.live.size();i++)d.live[i]=d.immutable[i]=i*37u;
  d.immutable[128]^=1u;
  if(revoked)d.immutable[0]^=1u;
  S snap(32u<<20);
  for(auto a:{0u,128u,320u,800u})assert(snap.add(base+a,100));
  assert(snap.prepare_parallel_seal(true));
  snap.select_parallel_atlas1162(use,&d,Data::raw,[&](std::uint32_t a,std::size_t){
   unsigned off=a-base;
   if(off==800)return Proof{nullptr,false};
   return Proof{d.immutable.data()+off,off!=128};
  },[&]{return revoked;});
  const auto split=snap.parallel_split();
  const auto read=[&](std::uint32_t a,std::size_t n,std::uint8_t*out){auto*p=Data::raw(&d,a,n);if(!p)return false;std::memcpy(out,p,n);return true;};
  auto part=[&](auto a,auto b){return indexed?snap.copy_parallel_partition_indexed443(a,b,read):snap.copy_parallel_partition(a,b,read);};
  assert(part(0,split)&&part(split,snap.planned_bytes()));
  auto f=snap.finalize_parallel_atlas944(read);
  assert(f.ok&&f.failed==(revoked?2u:1u)&&f.matches==(revoked?1u:2u));
  assert(f.skipped_bytes==(use?f.matches*100u:0u));
  assert(snap.finish_parallel_seal(true));
  for(auto off:{0u,128u,320u,800u}){
   auto*p=snap.raw_pointer(base+off,100);assert(p&&!std::memcmp(p,d.live.data()+off,100));++checks;
   if(use&&(off==320||(!revoked&&off==0)))assert(p==d.immutable.data()+off);
  }
 }
 std::printf("PASS %u full-range exact checks, including both partition implementations, audit mode, late revocation and mismatch fallback\n",checks);
}
