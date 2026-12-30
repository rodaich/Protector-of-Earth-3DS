#include "psp_source_texture_raw_v1146.hpp"
#include <fstream>
#include <cassert>
#include <iostream>
int main(int argc,char**argv){
 assert(argc==3);using namespace psp::v1132;psp::v1146::Bank b;
 assert(b.load(argv[1],argv[2],2u<<20));
 std::ifstream in(argv[1],std::ios::binary);std::vector<uint8_t>d((std::istreambuf_iterator<char>(in)),{});
 unsigned n=u32(d.data()+72),count=0;std::size_t at=80;
 for(unsigned i=0;i<n;++i){
  auto*p=d.data()+at;psp::v1146::Key key;for(unsigned j=0;j<9;++j)key[j]=u64(p+8*j);
  auto size=u32(p+72);uint32_t addr=0x08100000u+(i*0x30000u); // disjoint only up to n<300
  b.observe(key,addr,size);auto*raw=b.candidate(addr,size);assert(raw&&memcmp(raw,p+88,size)==0);assert(b.candidate(addr+1,size-1)==raw+1);
  assert(!b.candidate(addr,size+1));assert(b.token(raw,size)!=0);assert(!b.token(p+88,size));assert(b.token(raw+1,size-1)!=b.token(raw,size));
  auto previous=addr;addr=0x0a000000u; b.observe(key,addr,size);assert(!b.candidate(previous,size));assert(b.candidate(addr,size)==raw);
  at+=88+size;++count;
 }
 assert(at==d.size()&&count==n);b.report(stdout);
}
