#include <array>
#include <bit>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <prism_backend/runtime.hpp>
#include "fused_context.hpp"
struct Context{std::array<std::uint32_t,32>gpr{};std::uint32_t hi{},lo{},pc{};std::array<float,32>fpr{};std::uint32_t fcr31{};std::array<float,128>vfpu{};std::array<std::uint32_t,16>vfpu_ctrl{};};
std::uint32_t state=0x65103d1bu;std::uint32_t rng(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
bool same(const Context&a,const Context&b){return a.gpr==b.gpr&&a.hi==b.hi&&a.lo==b.lo&&a.pc==b.pc&&a.fcr31==b.fcr31&&a.vfpu_ctrl==b.vfpu_ctrl&&std::memcmp(a.fpr.data(),b.fpr.data(),sizeof(a.fpr))==0&&std::memcmp(a.vfpu.data(),b.vfpu.data(),sizeof(a.vfpu))==0;}
int main(){constexpr unsigned trials=100000;for(unsigned n=0;n<trials;++n){Context c{},got{};for(auto&x:c.gpr)x=rng();for(auto&x:c.fpr)x=std::bit_cast<float>(rng());for(auto&x:c.vfpu)x=std::bit_cast<float>(rng());for(auto&x:c.vfpu_ctrl)x=rng();c.hi=rng();c.lo=rng();c.pc=rng();c.fcr31=rng();if(n%7==0){c.vfpu[n%128]=std::bit_cast<float>(0x80000000u);c.fpr[n%32]=std::bit_cast<float>(0x7fa00001u);}
 prism_backend::State s{};prism09::copy_to(s,c);
 // Previous two-stage bridge reference, exactly as current Wire -> State.
 prism02::Wire w{};w.gpr=c.gpr;w.hi=c.hi;w.lo=c.lo;w.pc=c.pc;w.fcr31=c.fcr31;w.ctrl=c.vfpu_ctrl;std::memcpy(w.fpr.data(),c.fpr.data(),sizeof(w.fpr));std::memcpy(w.vfpu.data(),c.vfpu.data(),sizeof(w.vfpu));
 if(std::memcmp(s.gpr,w.gpr.data(),sizeof(s.gpr))||std::memcmp(s.fpr,w.fpr.data(),sizeof(s.fpr))||std::memcmp(s.vfpu_ctrl,w.ctrl.data(),sizeof(s.vfpu_ctrl))||s.hi!=w.hi||s.lo!=w.lo||s.pc!=w.pc||s.fcr31!=w.fcr31)return 1;
 for(unsigned i=0;i<128;++i)if(s.vfpu[i]!=w.vfpu[prism02::context_index(i)])return 2;
 prism09::copy_back(got,s);if(!same(c,got))return 3;
 }
 std::cout<<"synthetic_random_contexts="<<trials<<" full_bitwise_equivalence=1 exact_roundtrip=1 original_gameplay_validated=0\n";
}
