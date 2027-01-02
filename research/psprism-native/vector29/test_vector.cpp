#include <prism_backend/vfpu.hpp>
#include <array>
#include <random>
#include <cstring>
#include <cassert>
#include <iostream>
#include <bit>
using namespace prism_backend;
unsigned vi(unsigned reg,unsigned l){const unsigned m=(reg>>2)&7,c=reg&3,r=(reg>>5)&2;return reg&32?m*4+((r+l)&3)+c*32:m*4+c+((r+l)&3)*32;}
unsigned mi(unsigned reg,unsigned j,unsigned i){const unsigned m=(reg>>2)&7,c=reg&3,r=(reg>>5)&2;return reg&32?m*4+((r+i)&3)+((c+j)&3)*32:m*4+((c+j)&3)+((r+i)&3)*32;}
bool same(const State&a,const State&b){return std::memcmp(a.vfpu,b.vfpu,sizeof(a.vfpu))==0&&std::memcmp(a.vfpu_ctrl,b.vfpu_ctrl,sizeof(a.vfpu_ctrl))==0&&std::memcmp(a.gpr,b.gpr,sizeof(a.gpr))==0&&a.stop_reason==b.stop_reason;}
int main(){
 std::mt19937 r(29);unsigned mn=0,vn=0;
 for(unsigned reg=0;reg<128;++reg)for(unsigned i=0;i<512;++i){
  State a{};for(auto&v:a.vfpu)v=r();for(auto&v:a.vfpu_ctrl)v=r();for(auto&v:a.gpr)v=r();a.vfpu_ctrl[0]&=~0x000f0f00u;a.vfpu_ctrl[2]&=~0xf00u;State b=a;
  const uint32_t op=(60u<<26)|(28u<<21)|(3u<<16)|0x8080u|reg;
  execute_vfpu(a,op,0);for(unsigned j=0;j<4;++j)for(unsigned k=0;k<4;++k)b.vfpu[mi(reg,j,k)]=(j==k?0x3f800000u:0u);
  b.vfpu_ctrl[0]=b.vfpu_ctrl[1]=0xe4;b.vfpu_ctrl[2]=0;assert(same(a,b));++mn;
 }
 for(unsigned i=0;i<200000;++i){
  State a{};for(auto&v:a.vfpu){v=r();if((v&0x7f800000u)==0x7f800000u)v&=~0x00800000u;}for(auto&v:a.vfpu_ctrl)v=r();for(auto&v:a.gpr)v=r();
  a.vfpu_ctrl[0]=0xe4;a.vfpu_ctrl[1]=a.vfpu_ctrl[2]=0;State b=a;
  const unsigned vd=r()&127,vs=r()&127,vt=r()&127;
  const uint32_t op=(25u<<26)|(vt<<16)|(vs<<8)|0x8080u|vd;
  execute_vfpu(a,op,0);float s[4];const float t=std::bit_cast<float>(b.vfpu[vi(vt,0)]);
  for(unsigned k=0;k<4;++k)s[k]=std::bit_cast<float>(b.vfpu[vi(vs,k)])*t;
  for(unsigned k=0;k<4;++k)b.vfpu[vi(vd,k)]=std::bit_cast<uint32_t>(s[k]);b.vfpu_ctrl[1]=0xe4;
  assert(same(a,b));++vn;
 }
 std::cout<<mn<<" exact full-register matrix init cases; "<<vn<<" exact full-register finite broadcast multiplication cases\n";
}
