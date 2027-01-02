#include <psprecomp/allegrex_context.hpp>
#include <prism_backend/vfpu.hpp>
#ifndef SHARED_VIEW
#include "fused_context.hpp"
#endif
#include <bit>
#include <cstdint>
#include <random>
#include <set>
#include <fstream>
#include <iostream>
#include <cassert>
using namespace prism_backend;
int main(int argc,char**argv){
 assert(argc==2);std::ifstream f(argv[1],std::ios::binary);std::uint32_t pc,w;std::set<uint32_t> words;
 while(f.read(reinterpret_cast<char*>(&pc),4)&&f.read(reinterpret_cast<char*>(&w),4)){const unsigned op=w>>26;if(op==0x18||op==0x19||op==0x1b||op==0x34||op==0x3c||op==0x37)words.insert(w);}
 std::mt19937 g(34);uint64_t hash=1469598103934665603ull;unsigned count=0;
 auto feed=[&](uint32_t v){for(unsigned i=0;i<4;++i){hash^=(v>>(8*i))&255u;hash*=1099511628211ull;}};
 for(auto ins:words)for(unsigned i=0;i<64;++i){
    psprecomp::AllegrexContext c{};for(auto&x:c.gpr)x=g();c.gpr[0]=0;c.hi=g();c.lo=g();c.pc=g()&~3u;c.fcr31=g();
    for(auto&x:c.fpr)x=std::bit_cast<float>(static_cast<uint32_t>(g()));for(auto&x:c.vfpu)x=std::bit_cast<float>(static_cast<uint32_t>(g()));for(auto&x:c.vfpu_ctrl)x=g();
    if(i%3==0){c.vfpu_ctrl[0]=c.vfpu_ctrl[1]=0xe4;c.vfpu_ctrl[2]=0;}else if(i%3==1){c.vfpu_ctrl[0]&=0xfffffu;c.vfpu_ctrl[1]&=0xfffffu;c.vfpu_ctrl[2]&=0xfffu;}
#ifdef SHARED_VIEW
    State s(c.gpr.data(),c.hi,c.lo,c.fpr.data(),c.fcr31,c.vfpu.data(),c.vfpu_ctrl.data(),c.pc,&c);
#else
    State s{};prism09::copy_to(s,c);
#endif
    execute_vfpu(s,ins,0x08804000u);
    const auto a=g()&31u,b=g()&31u;set_f32(s,a,f32(s,b));s.fpr[b]=s.fpr[a];s.vfpu[g()&127u]=static_cast<uint32_t>(g());
#ifndef SHARED_VIEW
    prism09::copy_back(c,s);
#endif
    for(auto x:c.gpr)feed(x);feed(c.hi);feed(c.lo);feed(c.pc);feed(c.fcr31);for(auto x:c.fpr)feed(std::bit_cast<uint32_t>(x));for(auto x:c.vfpu)feed(std::bit_cast<uint32_t>(x));for(auto x:c.vfpu_ctrl)feed(x);feed(static_cast<uint32_t>(s.stop_reason));++count;
 }
 std::cout<<"cases="<<count<<" digest="<<std::hex<<hash<<"\n";
}
