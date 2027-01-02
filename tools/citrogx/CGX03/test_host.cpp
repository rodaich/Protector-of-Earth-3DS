#include "cgx_effect_packet.hpp"
#include <array>
#include <cassert>
#include <cstdio>
#include <random>
using U=std::uint32_t;
void one(std::array<U,64>& out,unsigned& i,U reg,U mask,U value){out[i++]=value;out[i++]=mask<<16|reg;}
void run(std::array<U,64>& out,unsigned& i,U reg,const U* v,unsigned n){out[i++]=v[0];out[i++]=0x800f0000u|((n-1)<<20)|reg;for(unsigned j=1;j<n;++j)out[i++]=v[j];if(!(n&1))out[i++]=0;}
int main(){std::mt19937 rng(20270102);
 for(unsigned t=0;t<100000;++t){cgx03::State s{};U*fields[]={&s.depth_enable,&s.cull,&s.z_scale,&s.z_offset,&s.alpha,&s.stencil_mode,&s.stencil_op,&s.depth,&s.blend_color,&s.blend,&s.logic,&s.color_op,&s.shadow,&s.early_enabled,&s.early_func,&s.early_data};for(auto f:fields)*f=rng();s.depth_enable&=1;s.early_enabled&=1;
 std::array<U,64>a,b;a.fill(0x7eadddad);b=a;unsigned i=0;
 one(b,i,0x06d,15,s.depth_enable);one(b,i,0x040,15,s.cull&3);U z[]={s.z_scale,s.z_offset};run(b,i,0x04d,z,2);U e[]={s.alpha,s.stencil_mode,s.stencil_op,s.depth};run(b,i,0x104,e,4);
 one(b,i,0x126,8,((0xaf02u>>(((s.depth>>4)&7u)*2u))&3u)<<24);one(b,i,0x103,15,s.blend_color);one(b,i,0x101,15,s.blend);one(b,i,0x102,15,s.logic);one(b,i,0x100,7,s.color_op);one(b,i,0x130,15,s.shadow);one(b,i,0x062,1,s.early_enabled);one(b,i,0x118,15,s.early_enabled);one(b,i,0x061,1,s.early_func);one(b,i,0x06a,7,s.early_data);
 assert(i==cgx03::packet_words);auto pristine=a;citrogx::Words shortw(a.data(),a.data()+i-1);assert(!cgx03::packet(shortw,s)&&a==pristine&&shortw.size()==0);citrogx::Words w(a.data(),a.data()+i);assert(cgx03::packet(w,s)&&w.size()==i&&a==b);
 }
 puts("CGX03 exact 100000 material/effect packets; bounded fallback");}
