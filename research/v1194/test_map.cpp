#include "v1194-generated-native-map-private.hpp"
#include <cassert>
int main(){
 using namespace psp::v1193;
 Registry<8192,8> r;
 unsigned total=0;
 assert(psp::v1194::descriptor_count>0);
 for(auto& d:psp::v1194::descriptors){
  r.clear();constexpr std::uint32_t base=0x08010000;
  assert(!r.bind(base,d.archive.file_info_bytes,d.archive,false));
  assert(r.bind(base,d.archive.file_info_bytes,d.archive,true));
  for(unsigned i=0;i<d.archive.count;++i){
   auto x=r.lookup(base+d.archive.blocks[i].offset);
   assert(x.valid&&x.id==d.archive.blocks[i].id&&x.source_offset==d.archive.blocks[i].offset);
   ++total;
  }
 }
 assert(total>0);
}
