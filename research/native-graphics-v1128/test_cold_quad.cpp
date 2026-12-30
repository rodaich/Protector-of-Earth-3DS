#include "psprecomp/allegrex_context.hpp"
#include "psp_quad_cold_v1125.hpp"
#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <random>
#include <vector>
#include <cstdio>
using C=psprecomp::AllegrexContext;
struct M{mutable std::array<uint32_t,64> words{};mutable std::vector<uint32_t> trace{};uint32_t aot_load32(uint32_t a)const{trace.push_back(a);return words[(a>>2)&63];}void aot_store32(uint32_t a,uint32_t v)const{trace.push_back(a|1);words[(a>>2)&63]=v;}};
template<unsigned R>void check(C&a,C&b,M&x,M&y,uint32_t adr){float v[4]{std::bit_cast<float>(x.aot_load32(adr)),std::bit_cast<float>(x.aot_load32(adr+4u)),std::bit_cast<float>(x.aot_load32(adr+8u)),std::bit_cast<float>(x.aot_load32(adr+12u))};a.write_vfpu_vector_ct<R,4>(v);psp::v1125::load<R>(b,y,adr);for(unsigned i=0;i<128;i++)assert(std::bit_cast<uint32_t>(a.vfpu[i])==std::bit_cast<uint32_t>(b.vfpu[i]));a.read_vfpu_vector_ct<R,4>(v);for(unsigned i=0;i<4;i++)x.aot_store32(adr+16u+4*i,std::bit_cast<uint32_t>(v[i]));psp::v1125::store<R>(b,y,adr+16u);assert(x.words==y.words&&x.trace==y.trace);}
int main(){std::mt19937 r(525);for(int t=0;t<10000;t++){C a,b;for(auto&f:a.vfpu)f=std::bit_cast<float>(static_cast<uint32_t>(r()));b=a;M x,y;for(auto&w:x.words)w=r();y=x;const uint32_t adr=(r()&~3u);check<17>(a,b,x,y,adr);check<0>(a,b,x,y,adr);check<8>(a,b,x,y,adr);check<20>(a,b,x,y,adr);check<19>(a,b,x,y,adr);check<11>(a,b,x,y,adr);}
std::puts("60,000 exact VFPU cold quad load/store pairs; ordered memory trace and complete state match");}
