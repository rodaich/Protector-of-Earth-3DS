#include "psp_source_external_v1140.hpp"
#include "psp_ge_read_snapshot_v113.hpp"
#include <cassert>
#include <thread>
#include <vector>
struct Memory {
 std::uint32_t addr;
 std::vector<std::uint8_t> contents;
 const std::uint8_t*raw_pointer(std::uint32_t a,std::size_t n)const{
  if(a<addr||std::uint64_t(a-addr)+n>contents.size())return nullptr;
  return contents.data()+a-addr;
 }
};
int main(int argc,char**argv){
 assert(argc==3);using namespace psp::v1140;using psp::v113::ReadSnapshot;auto&b=psp::v1132::bank;
 assert(b.load(argv[1],argv[2]));assert(b.prepare_resident(0,256*1024,256*1024,[](unsigned){return true;},[](auto,auto,auto){}));
 initialize();assert(resident_count>=2);
 auto&r=*b.source_record(resident_ids[0]);auto&s=*b.source_record(resident_ids[1]);
 assert(r.raw_n>4096&&s.raw_n>4096);
 constexpr std::uint32_t base=0x08800000,other=base+0x20000;
 Memory m{base,std::vector<std::uint8_t>(0x40000)};
 std::memcpy(m.contents.data(),b.source_raw(r),r.raw_n);
 std::memcpy(m.contents.data()+other-base,b.source_raw(s),s.raw_n);
 m.contents[other-base+19]^=1;
 for(mode=1;mode<=2;++mode){
  observe(r,base);observe(s,other);ReadSnapshot plan(32u<<20,512u<<10);
  assert(plan.add(base,r.raw_n)&&plan.add(other,s.raw_n)&&plan.prepare_parallel_seal(true));assert(select1145(plan,m));
  auto copy=[&](auto a,auto n,auto out){auto*p=m.raw_pointer(a,n);if(!p)return false;memcpy(out,p,n);return true;};
  const auto split=plan.parallel_split(),end=plan.planned_bytes();bool worker=false;
  std::thread t([&]{worker=plan.copy_parallel_partition_indexed443(split,end,copy);});
  bool owner=plan.copy_parallel_partition(0,split,copy);t.join();assert(owner&&worker);
  assert(finish1145(plan,copy)&&plan.finish_parallel_seal(true));audit1145(plan);
  assert(!memcmp(plan.raw_pointer(base,r.raw_n),m.raw_pointer(base,r.raw_n),r.raw_n));
  assert(!memcmp(plan.raw_pointer(other,s.raw_n),m.raw_pointer(other,s.raw_n),s.raw_n));
  if(mode==2){assert(plan.raw_pointer(base,r.raw_n)==b.source_raw(r));assert(plan.raw_pointer(other,s.raw_n)!=b.source_raw(s));}
  plan.reset_after_owner_fence();assert(!plan.raw_pointer(base,4));
 }
 assert(parallel.matches==2&&parallel.failed==2&&parallel.audits==1&&parallel.mismatch==0&&parallel.skipped_bytes==r.raw_n);
 report1145(stdout);
}
