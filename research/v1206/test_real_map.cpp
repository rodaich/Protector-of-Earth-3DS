#include "psp_script_dense_registry_v1206.hpp"
#include "v1195-generated-hash-map-private.hpp"
#include <cassert>
#include <cstdio>
int main(){
 static psp::v1206::DenseRegistry<> dense;
 static psp::v1193::Registry<8192,64> hashed;
 unsigned archives=0,entries=0;
 for(const auto&d:psp::v1195::descriptors){
  dense.clear();hashed.clear();
  constexpr unsigned base=0x08000000;
  if(d.archive.file_info_bytes>32u*1024u*1024u)continue;
  assert(hashed.bind(base,d.archive.file_info_bytes,d.archive,true));
  assert(dense.bind(base,d.archive.file_info_bytes,d.archive,true));
  assert(!dense.stats.pool_refused);
  ++archives;
  for(unsigned i=0;i<d.archive.count;++i){
   const auto&e=d.archive.blocks[i];auto p=dense.lookup(base+e.offset),q=hashed.lookup(base+e.offset);
   assert(p.valid&&q.valid&&p.id==q.id&&p.id==e.id);++entries;
   if((e.offset&4095u)!=4092)assert(!dense.lookup(base+e.offset+1).valid);
  }
  dense.unbind(base,d.archive.file_info_bytes);
  for(unsigned i=0;i<d.archive.count;++i)assert(!dense.lookup(base+d.archive.blocks[i].offset).valid);
 }
 std::printf("actual archive maps=%u exact original native entry offsets=%u\n",archives,entries);
 assert(archives>0&&entries>0);
}
