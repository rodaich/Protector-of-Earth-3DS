#include "../runtime/ben10/psp_packed_vertices_v44.hpp"
#include <cassert>
#include <array>
#include <cmath>
#include <cstdio>
struct Layout {unsigned size=12, pos_offset=0,pos_format=2,normal_offset=6,normal_format=1,uv_offset=9,uv_format=1,weight_offset=0,weight_format=0,weights=0,color_offset=0,color_format=0,morphs=1;bool through=false;};
int main(){
 Layout l;const uint8_t raw[12]={0,0x80,0,0x40,0xff,0x7f,0x80,0,0x7f,0x40,0x80,0};
 float d[8]={0,0,0,0,0,1,0,0}, w[8]={};unsigned char c[4]={12,34,56,78}, out[68]{};
 assert(psp::v44::pack(l,raw,1,out,36,d,c,w));
 float f[8];std::memcpy(f,out,32);assert(f[0]==-1.f&&f[1]==0.5f&&f[2]==32767.f/32768.f&&f[3]==-1.f&&f[4]==0.f&&f[5]==127.f/128.f&&f[6]==0.5f&&f[7]==1.f);
 assert(!std::memcmp(out+32,c,4));
 l.pos_offset=10;assert(!psp::v44::pack(l,raw,1,out,36,d,c,w));l.pos_offset=0;
 l.through=true;assert(!psp::v44::pack(l,raw,1,out,36,d,c,w));
 l.through=false;l.morphs=2;assert(!psp::v44::pack(l,raw,1,out,36,d,c,w));
 assert(psp::v44::omit_effect(true,false,false,true,true,false,false,true,12));
 assert(!psp::v44::omit_effect(true,true,false,true,true,false,false,true,12));
 assert(!psp::v44::omit_effect(true,false,false,true,true,true,false,true,12));
 assert(!psp::v44::omit_effect(true,false,false,true,true,false,false,true,13));
 puts("V44 packed vertices and effect guards PASS");
}
