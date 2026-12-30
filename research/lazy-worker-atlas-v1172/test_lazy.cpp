#include "psp_ge_read_snapshot_v113.hpp"
#include "psp_frozen_atlas_view_v1172.hpp"
#include <array>
#include <cassert>
#include <cstring>
#include <thread>
#include <random>
#include <cstdio>
constexpr auto base=0x08000000u;
struct Memory{
 std::array<std::uint8_t,16384> live{};
 static const std::uint8_t* raw(const void*o,std::uint32_t a,std::size_t n){
  const auto&m=*static_cast<const Memory*>(o);
  return a>=base&&std::uint64_t(a-base)+n<=m.live.size()?m.live.data()+a-base:nullptr;
 }
};
int main(){
 std::mt19937 rng(1317);unsigned checked=0;
 for(unsigned t=0;t<500;++t){
  Memory m;for(auto&x:m.live)x=rng();
  auto atlas=m.live;const std::uint32_t first=base+1024,last=base+14336;
  psp::v1172::View view{first,last,atlas.data()+1024};
  psp::v113::ReadSnapshot snap(32u<<20);
  struct R{unsigned offset,n;};std::array<R,12> rs{};
  unsigned at=128;
  for(auto &r:rs){r={at,100u+unsigned(rng()%500)};assert(snap.add(base+r.offset,r.n));at+=r.n+100u; }
  // Exact and deliberately mismatched candidate ranges, including split
  // ranges and ones outside the frozen address region.
  for(unsigned i=2;i<rs.size();i+=3)atlas[rs[i].offset+rs[i].n/2]^=1;
  assert(snap.prepare_parallel_seal(true));
  assert(snap.select_parallel_atlas_lazy1172(true,&m,Memory::raw,&view,psp::v1172::View::lookup));
  const auto split=snap.parallel_split(),end=snap.planned_bytes();
  auto read=[&](auto a,auto n,auto out){auto*p=Memory::raw(&m,a,n);if(!p)return false;std::memcpy(out,p,n);return true;};
  auto partition=[&](auto a,auto b){return t%2?snap.copy_parallel_partition(a,b,read):snap.copy_parallel_partition_indexed443(a,b,read);};
  bool other=false;
  std::thread worker([&]{other=partition(split,end);});
  bool own=partition(0,split);worker.join();assert(own&&other);
  auto f=snap.finalize_parallel_atlas944(read);assert(f.ok&&snap.finish_parallel_seal(true));
  unsigned matches=0,fails=0;
  for(auto r:rs){
   auto*p=snap.raw_pointer(base+r.offset,r.n);assert(p&&!std::memcmp(p,m.live.data()+r.offset,r.n));++checked;
   auto*c=view.candidate(base+r.offset,r.n);
   if(c&&!std::memcmp(c,m.live.data()+r.offset,r.n)){++matches;assert(p==c);}
   else if(c){++fails;assert(p!=c);}
  }
  assert(f.matches==matches&&f.failed==fails);
 }
 std::printf("PASS %u exact ranges across 500 concurrent snapshot partitions\n",checked);
}
