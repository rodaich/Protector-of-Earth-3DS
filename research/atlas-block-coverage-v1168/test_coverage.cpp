#include "psp_source_coverage_proof_v1168.hpp"
#include <array>
#include <cassert>
#include <random>
#include <cstdio>
constexpr auto base=0x08000000u;
struct Watch{
 static constexpr unsigned begin=0,size=4096*4,page_base=0,page_count=4;
 std::array<unsigned,page_count> state{1,1,1,1};
 unsigned take(unsigned p){auto s=state[p];if(s==1)state[p]=0;return s;}
 void mark(unsigned a){state[a>>12]|=1;}
 void expose(unsigned a){state[a>>12]|=3;}
};
struct Memory{std::array<std::uint8_t,Watch::size> bytes{};
 const std::uint8_t*raw_pointer(unsigned a,unsigned n)const{return a>=base&&std::uint64_t(a-base)+n<=bytes.size()?bytes.data()+a-base:nullptr;}};
struct Atlas{std::array<std::uint8_t,Watch::size> bytes{};
 unsigned guest_region_begin()const{return base+3;}
 unsigned guest_region_end()const{return base+Watch::size-3;}
 const std::uint8_t* region_source(unsigned a,unsigned n)const{return a>=guest_region_begin()&&std::uint64_t(a)+n<=guest_region_end()?bytes.data()+a-base:nullptr;}
};
int main(){
 std::mt19937 rng(42);unsigned long checks=0,exact_hits=0;
 for(unsigned mode:{1u,2u}){
  Watch w;Memory m;Atlas a;for(auto&i:a.bytes)i=rng();m.bytes=a.bytes;
  psp::v1168::CoverageProof<Watch> proof;proof.mode=mode;
  for(unsigned i=0;i<200000;++i){
   if(i%113==0){auto p=rng()%m.bytes.size();m.bytes[p]^=0x80;w.mark(p);}
   if(i%313==0){auto p=rng()%m.bytes.size();m.bytes[p]=a.bytes[p];w.mark(p);}
   if(i==150000)w.expose(4096);
   auto off=3u+rng()%(Watch::size-128u),n=1u+rng()%100u;const auto*src=a.region_source(base+off,n);
   assert(src);auto r=proof.select(m,w,a,base+off,n,src);
   bool exact=!std::memcmp(m.raw_pointer(base+off,n),src,n);
   if(r.owner_exact)assert(exact&&r.source==src&&mode==2u);
   if(!r.source)assert(!exact);
   ++checks;exact_hits+=r.owner_exact;
   assert(!proof.revoked());
  }
  proof.report(stdout);
 }
 // Negative control: bypass the watch deliberately. Independent A audit
 // must notice the false covered hit and revoke; never publish owner proof.
 {
  Watch w;Memory m;Atlas a;m.bytes=a.bytes;
  psp::v1168::CoverageProof<Watch> proof;proof.mode=1;
  const auto*src=a.region_source(base+64,64);
  auto first=proof.select(m,w,a,base+64,64,src);
  assert(first.source==src&&!first.owner_exact&&!proof.revoked());
  m.bytes[65]=1; // Deliberate missed writer notification in this test only.
  auto reject=proof.select(m,w,a,base+64,64,src);
  assert(!reject.source&&!reject.owner_exact&&proof.revoked()&&proof.stats().audit_fail==1);
 }
 assert(exact_hits>1000);
 std::printf("PASS %lu random exact source ranges, dirty pages and exposure\n",checks);
}
