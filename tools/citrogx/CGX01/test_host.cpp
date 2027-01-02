#include "cgx_bridge.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <random>
int main(){
 std::mt19937 rng(1249);unsigned admitted=0,refused=0;
 std::array<std::uint32_t,300> val{},a{},b{};
 for(unsigned t=0;t<200000;++t){
  for(auto&x:val)x=rng();a.fill(0x7eedbee1);b=a;
  unsigned count=(t%3==0)?1:(rng()%260), reg=rng()%1024, mask=(t%3==1)?15:rng()%16;
  unsigned header=reg|(mask<<16)|((t%3==1)?0x80000000u:0u);
  if(t%11==0)header|=0x20000000u;
  unsigned offset=(rng()%10)*2, initial=offset,size=rng()%300;
  auto ok=cgx01::emit(a.data(),size,offset,header,val.data(),count);
  if(!ok){assert(a==b&&offset==initial);++refused;continue;}
  assert(count>=1&&count<=256);b[initial]=val[0];b[initial+1]=header|((count-1)<<20);
  for(unsigned i=1;i<count;++i)b[initial+i+1]=val[i];if(!(count&1))b[initial+count+1]=0;
  assert(offset==initial+count+1+(!(count&1))&&a==b);++admitted;
 }
 unsigned off=4;a.fill(0x11111111);b=a;assert(!cgx01::emit(a.data(),300,off,0x800f0044,a.data()+5,8));assert(a==b&&off==4);
 // A single aliased parameter is loaded before destination write.
 a[5]=0x12345678;assert(cgx01::emit(a.data(),300,off,0x000f0044,a.data()+5,1));assert(a[4]==0x12345678&&a[5]==0x000f0044&&off==6);
 std::printf("CGX01 host exact: %u admitted %u refused, 200000 cases\n",admitted,refused);
}
