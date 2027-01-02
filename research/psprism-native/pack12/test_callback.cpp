#include "psprecomp/runtime.hpp"
#include "psp_ge_pack_v445.hpp"
#include <array>
#include <cstring>
#include <iostream>
namespace psprecomp {std::int32_t runtime_thread_uid()noexcept{return 1;}const char* runtime_thread_name()noexcept{return "test";}std::uint32_t runtime_dispatch_pc()noexcept{return 0;}}
std::uint32_t st=0x9c3e2d10u;std::uint32_t rng(){st^=st<<13;st^=st>>17;st^=st<<5;return st;}
template<class C>bool variant(unsigned mode,C&c,psprecomp::GuestMemory&m){auto f=m.aot_fast_view();auto ref=[&](std::uint32_t a,std::uint32_t v){return m.aot_load_word_right(a,v);};switch(mode){case 0:return psp::v445::pack<12u,3u,0x40000000u,0x41000000u,false>(c,f,ref);case 1:return psp::v445::pack<12u,3u,0x3a000000u,0x3b000000u,true>(c,f,ref);case 2:return psp::v445::pack<16u,4u,0x3e000000u,0x3f000000u,false>(c,f,ref);default:return psp::v445::pack<12u,3u,0x3c000000u,0x3d000000u,true>(c,f,ref);}}
int main(){psprecomp::GuestMemory a,b;constexpr auto base=psprecomp::GuestMemory::kPhysicalBase;auto*ap=a.raw_pointer(base,a.size());auto*bp=b.raw_pointer(base,b.size());for(unsigned i=0;i<a.size();++i)ap[i]=bp[i]=rng();psp::v445::mode=psp::v445::Mode::Audit;for(unsigned i=0;i<100000;++i){psprecomp::AllegrexContext x{};for(auto&v:x.gpr)v=rng();unsigned mode=i%4;auto src=base+rng()%0x100000u,dst=(base+0x200000u+rng()%0x100000u)&~3u;auto ptr=base+0x400000u+(rng()%0x100000u&~3u);x.gpr[6]=src;x.gpr[2]=dst;x.gpr[4]=ptr;a.aot_store32(ptr+8,dst);b.aot_store32(ptr+8,dst);auto y=x;struct PointerContext{std::uint32_t*gpr;}p{y.gpr.data()};if(!variant(mode,x,a)||!variant(mode,p,b)||x.gpr!=y.gpr||std::memcmp(a.raw_pointer(dst,68),b.raw_pointer(dst,68),68))return 1;}
 if(std::memcmp(ap,bp,a.size()))return 2;std::cout<<"actual_existing_pack_callbacks=100000 identical_GPR_and_memory=1 existing_reference_audits="<<psp::v445::stats.audits<<" mismatch="<<psp::v445::stats.mismatch<<" original_replay_validated=0\n";return psp::v445::stats.mismatch!=0;}
