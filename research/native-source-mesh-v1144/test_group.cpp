#include "psp_source_mesh_bank_v1132.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
int main(int argc,char**argv){
 assert(argc==3);
 std::string boot=argv[2];
 unsigned banks=0,records=0,resident=0,primary=0;
 for(auto &f:std::filesystem::directory_iterator(argv[1])){
  if(f.path().extension()!=".bin")continue;psp::v1132::Bank b;
  assert(b.load(f.path().c_str(),boot,1024*1024));
  std::vector<uint8_t> arena(384*1024); b.mode=3;
  const unsigned base=4096;
  bool ok=b.prepare_resident(base,arena.size(),256*1024,[&](unsigned n){return n<=arena.size();},[&](unsigned off,const uint8_t*p,unsigned n){assert(off>=base&&off+n<=arena.size());memcpy(arena.data()+off,p,n);});
  assert(ok);
  for(unsigned i=0;i<b.source_count();++i){auto&r=*b.source_record(i);++records;
   auto*hit=b.lookup(r.key,b.source_raw(r),r.raw_n,nullptr,0);assert(hit);
   if(r.resident_offset!=~0u){assert(!memcmp(arena.data()+r.resident_offset,b.source_raw(r),r.raw_n));++resident;if(r.expected_uses>=1024)++primary;}
  }

  ++banks;
 }
 std::cout<<banks<<" groups, "<<records<<" exact records, "<<resident<<" resident, "<<primary<<" primary resident; PASS\n";
}
