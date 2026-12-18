#define PSP_GE_V53
#define PSP_GE_V54
#include "../runtime/ben10/psp_hot_v41.hpp"
#include <cassert>
int main(){
 for(unsigned op=0;op<256;++op){
  unsigned w[]={0x12000001,0x10000002,0x14000000,0x01000005,op<<24,0x04000000};
  for(unsigned n=0;n<=6;++n){
   unsigned i=0;
   auto got=psp::v41::v45_plain_run(reinterpret_cast<unsigned char*>(w),n,[&](unsigned c,unsigned a){
    assert(((c<<24)|a)==w[i]);++i;
   });
   bool ok=psp::v41::plain_register(op)||op==0||op==1||op==2||op==16||op==19||op==20;
   assert(got==i&&got==std::min(n,ok?5u:4u));
  }
 }
}
