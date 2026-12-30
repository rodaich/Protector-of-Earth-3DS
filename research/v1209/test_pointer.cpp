#include "psp_script_pointer_registry_v1209.hpp"
#include <cassert>
using namespace psp;
int main(){
 using R=v1209::PointerRegistry<8,8,2>;R r;
 static constexpr v1193::Block a[]={{4,1},{8,2},{4096+8,3},{8192+8,4}};
 constexpr v1193::Archive ar{12288,0,12288,a,4};
 constexpr unsigned base=0x08000000;
 assert(!r.bind(base,12288,ar,false));
 assert(r.bind(base,12288,ar,true));
 assert(r.lookup(base+4).valid&&r.lookup(base+4).id==1&&r.lookup_id(base+4)==1);
 assert(r.lookup(base+8).id==2&&r.lookup(base+4096+8).id==3);
 assert(!r.lookup(base+8192+8).valid&&r.stats.pool_refused==1);
 assert(!r.lookup(base+12).valid&&!r.lookup(base+5).valid);
 assert(r.lookup(0x88000004).id==1);
 r.unbind(base+200,4);assert(!r.lookup(base+4).valid&&!r.lookup(base+4096+8).valid&&r.stats.resident_pages==0&&r.lookup_id(base+4)==0);
 assert(r.bind(base,12288,ar,true));
 static constexpr v1193::Block c[]={{4,77}};constexpr v1193::Archive cr{4096,0,4096,c,1};
 assert(r.bind(base+4096,4096,cr,true));
 assert(!r.lookup(base+4).valid&&r.lookup(base+4096+4).id==77&&!r.lookup(base+4096+8).valid);
 r.clear();assert(!r.lookup(base+4096+4).valid);
 // Disjoint archives sharing one guest page. New exact mapping replaces
 // only that page's older acceleration; no stale entry or false lookup.
 static constexpr v1193::Block s[]={{4,12}};constexpr v1193::Archive sr{128,0,128,s,1};
 assert(r.bind(base,128,sr,true)&&r.lookup(base+4).id==12);
 assert(r.bind(base+128,128,sr,true)&&r.lookup(base+132).id==12);
 assert(!r.lookup(base+4).valid&&r.lookup_id(base+4)==0);
 r.unbind(base,128);assert(r.lookup(base+132).id==12);
}
