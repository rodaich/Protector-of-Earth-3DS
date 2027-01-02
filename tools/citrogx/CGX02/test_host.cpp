#include "cgx_draw_packet.hpp"
#include <array>
#include <random>
#include <cassert>
#include <cstdio>
using U=std::uint32_t;
// Independent reference derived from official libcitro3d v1.7.1 draw sources.
void ref(std::array<U,64>& out,unsigned& i,U reg,U mask,U value){out[i++]=value;out[i++]=(mask<<16)|reg;}
int main(){std::mt19937 rng(20270102);unsigned arr=0,elem=0;
 for(unsigned trial=0;trial<100000;++trial){
  std::array<U,64> a,b;a.fill(0x1234babe);b=a;U prim=(rng()%4)*256u,first=rng(),count=rng(),index=rng();unsigned n=0;
  bool e=trial&1;if(e){
   ref(b,n,0x25e,2,prim?prim:0x300);ref(b,n,0x25f,15,1);ref(b,n,0x227,15,index);ref(b,n,0x228,15,count);ref(b,n,0x22a,15,0);
   if(!prim){ref(b,n,0x229,2,256);ref(b,n,0x253,2,256);}
   ref(b,n,0x245,1,0);ref(b,n,0x22f,15,1);ref(b,n,0x245,1,1);
   if(!prim){ref(b,n,0x229,2,0);ref(b,n,0x253,2,0);}
   ref(b,n,0x231,15,1);ref(b,n,0x25e,8,0);ref(b,n,0x25e,8,0);++elem;
  }else{
   ref(b,n,0x25e,2,prim);ref(b,n,0x25f,15,1);ref(b,n,0x227,15,0x80000000u);ref(b,n,0x228,15,count);ref(b,n,0x22a,15,first);
   ref(b,n,0x253,1,1);ref(b,n,0x245,1,0);ref(b,n,0x22e,15,1);ref(b,n,0x245,1,1);ref(b,n,0x253,1,0);ref(b,n,0x231,15,1);++arr;
  }
  auto pristine=a;citrogx::Words shortbuf(a.data(),a.data()+n-1);assert(!(e?cgx02::elements(shortbuf,prim,count,index):cgx02::arrays(shortbuf,prim,first,count)));assert(a==pristine&&shortbuf.size()==0);
  citrogx::Words w(a.data(),a.data()+n);assert(e?cgx02::elements(w,prim,count,index):cgx02::arrays(w,prim,first,count));assert(w.size()==n&&a==b);
 }
 std::printf("CGX02 exact %u arrays %u elements, atomic short buffer fallback\n",arr,elem);
}
