#include "psp_script_pointer_registry_v1209.hpp"
#include "v1195-generated-hash-map-private.hpp"
#include "v1206-real-load-events-private.hpp"
#include <cassert>
#include <cstdio>
int main(){
 static psp::v1209::PointerRegistry<> dense;
 static psp::v1193::Registry<8192,64> hashed;
 unsigned binds=0;
 for(const auto&e:ev1206){
  dense.unbind(e.dst,e.size);hashed.unbind(e.dst,e.size);
  if(e.bind<0)continue;
  auto&a=psp::v1195::descriptors[e.bind].archive;
  assert(dense.bind(e.base,e.bytes,a,true)==hashed.bind(e.base,e.bytes,a,true));
  ++binds;
 }
 unsigned hits=0,visits=0,misses=0;
 for(const auto&p:pc1206){
  auto d=dense.lookup(p.pc),h=hashed.lookup(p.pc);
  assert(d.valid==h.valid&&dense.lookup_id(p.pc)==(h.valid?h.id:0u));
  if(d.valid){assert(d.id==h.id&&d.source_offset==h.source_offset);++hits;visits+=p.visits;}else ++misses;
 }
 assert(!dense.stats.pool_refused&&hits&&binds);
 for(unsigned off=0;off<32u*1024u*1024u;off+=4u){
  auto a=dense.lookup(0x08000000u+off);
  assert(dense.lookup_id(0x08000000u+off)==(a.valid?a.id:0u));
 }

 std::printf("binds=%u live_pcs=%u hit_pcs=%u estimated_hit_visits=%u miss_pcs=%u peak_pages=%u pool_refused=%u\n",binds,hits+misses,hits,visits,misses,dense.stats.peak_pages,dense.stats.pool_refused);
}
