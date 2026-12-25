#include "psp_avc_native_rows_v670.hpp"
#include <cassert>
#include <cstring>
#include <random>
#include <cstdio>
int main(){
 std::mt19937 r(670);std::array<std::uint8_t,480> y;std::array<std::uint8_t,240> u,v;
 std::array<std::uint8_t,1920> out,expect;
 unsigned checks=0;
 for(unsigned n=0;n<2048;++n){
    for(auto &i:y)i=std::uint8_t(r());for(auto &i:u)i=std::uint8_t(r());for(auto &i:v)i=std::uint8_t(r());
    for(bool full:{false,true})for(unsigned fmt=0;fmt<4;++fmt){
       const unsigned bpp=fmt==3?4:2;
       out.fill(0xa7);expect.fill(0xa7);
       for(unsigned x=0;x<480;++x){
          const int uu=int(u[x/2])-128,vv=int(v[x/2])-128;
          const int l=full?int(y[x])*256:std::max(0,int(y[x])-16)*298;
          auto clip=[](int x){return std::uint8_t(std::clamp(x,0,255));};
          auto a=clip((l+(full?359:409)*vv+128)>>8),b=clip((l-(full?88:100)*uu-(full?183:208)*vv+128)>>8),c=clip((l+(full?454:516)*uu+128)>>8);
          if(bpp==4){expect[4*x]=a;expect[4*x+1]=b;expect[4*x+2]=c;expect[4*x+3]=255;}
          else{const unsigned p=fmt==0?((a>>3)|((b>>2)<<5)|((c>>3)<<11)):fmt==1?((a>>3)|((b>>3)<<5)|((c>>3)<<10)|0x8000u):((a>>4)|((b>>4)<<4)|((c>>4)<<8)|0xf000u);expect[2*x]=p;expect[2*x+1]=p>>8;}
       }
       ben10::media_v670::row(full,fmt,y.data(),u.data(),v.data(),out.data());assert(out==expect);++checks;
    }
 }
 std::printf("%u exact rows across all four original formats and range modes\n",checks);
}
