#include "cgx_state_cache.hpp"
#include <array>
#include <random>
#include <cassert>
#include <cstdio>
using U=std::uint32_t;
using Reg=std::array<U,1024>;
void execute(const U* p,unsigned words,Reg& state){
 unsigned i=0;while(i<words){U h=p[i+1];unsigned r=h&0xffff,n=((h>>20)&0x7ff)+1,m=(h>>16)&15;U mask=0;for(unsigned j=0;j<4;++j)if(m&(1u<<j))mask|=0xffu<<(8*j);assert(r<1024&&i+n+1+(!(n&1))<=words);
 for(unsigned j=0;j<n;++j){const auto v=p[i+(j?j+1:0)];assert(r<1024);state[r]=(state[r]&~mask)|(v&mask);if(h>>31)++r;}
 i+=n+1+(!(n&1));}
}
int main(){std::mt19937 rng(20270102);unsigned long long removed=0;for(unsigned i=0;i<100000;++i){
 cgx03::State a{U(rng()&1u),U(rng()%4),U(rng()),U(rng()),U(rng()),U(rng()),U(rng()),U(rng()),U(rng()),U(rng()),U(rng()),U(rng()),U(rng()),U(rng()&1u),U(rng()),U(rng())};auto b=a;if(i%3)b.blend=rng();if(i%5)b.depth=rng();if(i%7)b.early_data=rng();if(i%11)b.alpha=rng();if(i%13)b.color_op=rng();if(i%17)b.z_scale=rng();
 U x[34]{},y[34]{},z[34]{};citrogx::Words wx(x,x+34),wy(y,y+34),wz(z,z+34);assert(cgx03::packet(wx,a)&&cgx03::packet(wy,b)&&cgx04::delta(wz,b,&a));assert(wx.size()==34&&wy.size()==34);Reg full{},reduced{};execute(x,34,full);reduced=full;execute(y,34,full);execute(z,wz.size(),reduced);assert(full==reduced);removed+=34-wz.size();
 U safe[]{1,0x000f022e,1,0x000f0228};U conflict[]{1,0x000f0104};U incremental[]{1,0x801f0103,2,0};assert(cgx04::compatible_gap(safe,4)&&!cgx04::compatible_gap(conflict,2)&&!cgx04::compatible_gap(incremental,4)&&!cgx04::compatible_gap(incremental,2)&&!cgx04::compatible_gap(safe,3));
 }
 std::printf("CGX04 exact %u state transitions, %llu omitted pure words; bounded conflict rejection\n",100000,removed);
}
