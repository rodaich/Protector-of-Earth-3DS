#include "psp_script_binding_v1193.hpp"
#include <cassert>
using namespace psp::v1193;
int main(){
 const Block a[]={{0x100,1},{0x104,2},{0x800,3}};
 Archive d{0x1000,0x100,0x900,a,3};
 Registry<8192,4> r;
 assert(!r.bind(0x08810000,0x1000,d,false));
 assert(r.bind(0x08810000,0x1000,d,true));
 auto x=r.lookup(0x08810104);assert(x.valid&&x.id==2&&x.source_offset==0x104);
 assert(r.lookup(0x48810104).id==2);assert(!r.lookup(0x08810108).valid);assert(!r.lookup(0x08810105).valid);
 const Block b[]={{0x100,4}};Archive e{0x800,0x100,0x400,b,1};
 auto old=x.generation;
 assert(r.bind(0x08810800,0x800,e,true)); // overlapping newer record
 assert(!r.lookup(0x08810104).valid);assert(r.lookup(0x08810900).id==4);
 assert(r.lookup(0x08810900).generation!=old);
 r.unbind(0x08810800,0x800);assert(!r.lookup(0x08810900).valid);
 assert(r.bind(0x08810000,0x800,e,true));assert(r.lookup(0x08810100).id==4);
 assert(r.bind(0x08810800,0x800,e,true)); // disjoint but share page
 assert(!r.lookup(0x08810100).valid);assert(r.lookup(0x08810900).id==4);
 r.unbind(0x08810000,0x800);assert(r.lookup(0x08810900).id==4);
 const Block bad[]={{0x200,2},{0x100,1}};Archive z{0x800,0x100,0x400,bad,2};
 assert(!r.bind(0x08812000,0x800,z,true));
 assert(!r.bind(0x09ffff00,0x800,e,true));
 assert(!r.bind(0x08814000,0x400,e,true));r.clear();assert(!r.lookup(0x08810900).valid);
}
