#include <prism_backend/vfpu.hpp>
#include "psprecomp/allegrex_context.hpp"
#include "wire.hpp"
#include <bit>
#include <cstdint>
#include <iostream>
#include <algorithm>
std::uint32_t rng=0xa93f51a3u;std::uint32_t next(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(){
 const std::uint32_t special[]{0u,0x80000000u,0x7f800000u,0xff800000u,0x7f800001u,0x7fc12345u,0xffc12345u,1u,0x80000001u,0x3f800000u,0xbf800000u,0x40000000u};
 unsigned long long cases=0,adversarial=0;
 for(unsigned i=0;i<100000;++i){
  psprecomp::AllegrexContext ref{};prism_backend::State cpu{};
  for(unsigned j=0;j<128;++j){auto bits=i%3?next():special[next()%std::size(special)];ref.vfpu[prism02::context_index(j)]=std::bit_cast<float>(bits);cpu.vfpu[j]=bits;}
  for(unsigned j=0;j<16;++j)ref.vfpu_ctrl[j]=cpu.vfpu_ctrl[j]=next();
  if(i%2){ref.vfpu_ctrl[0]=cpu.vfpu_ctrl[0]=next()&0xfffffu;ref.vfpu_ctrl[1]=cpu.vfpu_ctrl[1]=next()&0xfffffu;ref.vfpu_ctrl[2]=cpu.vfpu_ctrl[2]=next()&0xfffu;}
  else{ref.vfpu_ctrl[0]=cpu.vfpu_ctrl[0]=0xe4;ref.vfpu_ctrl[1]=cpu.vfpu_ctrl[1]=0xe4;ref.vfpu_ctrl[2]=cpu.vfpu_ctrl[2]=0;}
  const bool max=i&1;const unsigned d=17,s=17,t=18;
  auto word=(0x1bu<<26)|((max?3u:2u)<<23)|(t<<16)|(s<<8)|d|0x8080u;
  ref.execute_vfpu_vminmax(d,s,t,4,max);
  prism_backend::execute_vfpu(cpu,word,0x088064e0u);
  for(unsigned j=0;j<128;++j){if(std::bit_cast<std::uint32_t>(ref.vfpu[prism02::context_index(j)])!=cpu.vfpu[j]){std::cerr<<"mismatch case="<<i<<" lane="<<j<<"\n";return 1;}}
  for(unsigned j=0;j<16;++j)if(ref.vfpu_ctrl[j]!=cpu.vfpu_ctrl[j]){std::cerr<<"control mismatch "<<i<<" "<<j<<"\n";return 2;}
  ++cases;if(i%3==0)++adversarial;
 }
 // Exhaust all signed-zero/nonfinite pairs with destination saturation modes.
 for(auto s:special)for(auto t:special)for(unsigned max=0;max<2;++max){
  if(psprecomp::AllegrexContext::vfpu_minmax_bits(s,t,max)!=prism_backend::prism15_minmax_bits(s,t,max))return 3;
 }
 std::cout<<"exact original-reference VFPU cases="<<cases<<" adversarial="<<adversarial<<" pair_cases="<<std::size(special)*std::size(special)*2<<" zero mismatches\n";
}
