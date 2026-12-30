#include "psp_source_atlas_v1142.hpp"
#include <fstream>
#include <cassert>
#include <iostream>
int main(int argc,char**argv){
 assert(argc==4);using namespace psp::v1132;Bank b;psp::v1142::Atlas a;
 assert(b.load(argv[1],argv[3]));assert(a.load(argv[2],argv[3],1024*1024));
 std::vector<uint8_t> arena(1792u*1024u);b.mode=6;
 assert(b.prepare_resident(786432u,arena.size(),512u*1024u,[&](unsigned end){return end<=arena.size();},[&](unsigned offset,const uint8_t*p,unsigned bytes){memcpy(arena.data()+offset,p,bytes);},true));
 assert(b.stats().resident_records==b.source_count());
 assert(a.bind_bank(b)>=b.source_count());
 std::ifstream in(argv[2],std::ios::binary);std::vector<uint8_t>d((std::istreambuf_iterator<char>(in)),{});auto start=u32(d.data()+72),sz=u32(d.data()+76),nr=u32(d.data()+80);
 const uint32_t base=0x08cadf40;unsigned found=0;
 for(unsigned i=0;i<b.source_count();++i){auto&r=*b.source_record(i);assert(r.resident_offset!=~0u&&memcmp(arena.data()+r.resident_offset,b.source_raw(r),r.raw_n)==0);
  for(unsigned j=0;j<nr;++j){auto*p=d.data()+120+48*j;Key key{u32(p),u32(p+4),u32(p+8),u32(p+12),u32(p+16),u32(p+20),u32(p+24),u32(p+28)};auto off=u32(p+36);
   if(key==r.key&&u32(p+32)==r.raw_n&&!memcmp(b.source_raw(r),d.data()+d.size()-sz+off-start,r.raw_n)){a.observe(r,base+off,b);break;}
  }
 }
 assert(a.confirmed_base()==base);
 for(unsigned i=0;i<b.source_count();++i){auto&r=*b.source_record(i);for(unsigned j=0;j<nr;++j){auto*p=d.data()+120+48*j;Key k{u32(p),u32(p+4),u32(p+8),u32(p+12),u32(p+16),u32(p+20),u32(p+24),u32(p+28)};auto off=u32(p+36);
   if(k==r.key&&u32(p+32)==r.raw_n&&!memcmp(b.source_raw(r),d.data()+d.size()-sz+off-start,r.raw_n)){
    auto*raw=a.region_source(base+off,r.raw_n);auto*q=a.find_exact_record(k,raw,r.raw_n,b);assert(raw&&q&&q->key==r.key&&!memcmp(b.source_raw(*q),b.source_raw(r),r.raw_n));
    assert(b.note_exact_atlas(q)&&b.resident(*q,true)!=~0u);assert(!a.find_exact_record(k,raw+1,r.raw_n,b));++found;break;}
  }}
 assert(found==b.source_count());b.report(stdout);std::cout<<"All original source meshes native resident and immutable atlas identity exact\n";
}
