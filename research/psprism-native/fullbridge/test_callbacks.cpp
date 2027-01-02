#include <prism_backend/runtime.hpp>
#include "wire.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
struct Test {std::array<std::uint8_t,1024> mem{};unsigned reads{},writes{};};
static std::uint32_t rd(void*p,unsigned k,std::uint32_t a,std::uint32_t old){
 auto&t=*static_cast<Test*>(p);++t.reads;assert(k>=1&&k<=6&&a<1020);
 if(k<=4){std::uint32_t v=0;for(unsigned i=0;i<k;++i)v|=std::uint32_t(t.mem[a+i])<<(8*i);return v;}
 unsigned o=a&3;if(k==5){for(unsigned i=0;i<=o;++i){auto sh=8*(3-o+i);old=(old&~(255u<<sh))|(std::uint32_t(t.mem[(a&~3u)+i])<<sh);}}
 else for(unsigned i=o;i<4;++i){auto sh=8*(i-o);old=(old&~(255u<<sh))|(std::uint32_t(t.mem[(a&~3u)+i])<<sh);}
 return old;
}
static void wr(void*p,unsigned k,std::uint32_t a,std::uint32_t v){
 auto&t=*static_cast<Test*>(p);++t.writes;assert(k>=1&&k<=6&&a<1020);
 if(k<=4){for(unsigned i=0;i<k;++i)t.mem[a+i]=v>>(8*i);return;}
 unsigned o=a&3;if(k==5){for(unsigned i=0;i<=o;++i)t.mem[(a&~3u)+i]=v>>(8*(3-o+i));}
 else for(unsigned i=o;i<4;++i)t.mem[(a&~3u)+i]=v>>(8*(i-o));
}
int main(){
 using namespace prism_backend;State s{};Test t;
 // Deliberately non-null direct memory: callbacks must still win, preserving
 // current runtime's VRAM and memory observer authority.
 std::array<std::uint8_t,1024> forbidden{};s.memory=forbidden.data();s.memory_size=forbidden.size();s.memory_base=0;
 s.bridge_opaque=&t;s.bridge_read=rd;s.bridge_write=wr;
 std::uint32_t seed=0x43505832u;
 auto rng=[&](){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;};
 for(unsigned i=0;i<100000;++i){
   unsigned a=(rng()%252)*4u+(rng()&3u);auto v=rng(),old=rng();
   store8(s,a,std::uint8_t(v));assert(load8(s,a)==std::uint8_t(v));
   store16(s,a,std::uint16_t(v));assert(load16(s,a)==std::uint16_t(v));
   store32(s,a,v);assert(load32(s,a)==v);
   Test ref=t;wr(&ref,5,a,v);store_word_left(s,a,v);assert(t.mem==ref.mem);
   auto expected=rd(&ref,5,a,old);assert(load_word_left(s,a,old)==expected);
   wr(&ref,6,a,v);store_word_right(s,a,v);assert(t.mem==ref.mem);
   expected=rd(&ref,6,a,old);assert(load_word_right(s,a,old)==expected);
 }
 for(auto x:forbidden)assert(!x);
 assert(t.reads==500000&&t.writes==500000);
 std::array<bool,128> seen{};for(unsigned i=0;i<128;++i){auto n=prism02::context_index(i);assert(n<128&&!seen[n]);seen[n]=true;}
 std::printf("synthetic_callback_ops=%u default_backing_untouched=1 vfpu_permutation_bijective=1\n",t.reads+t.writes);
}
