#include "bulk_ram.hpp"
#include <iostream>
#include <cstring>
namespace psprecomp {std::int32_t runtime_thread_uid()noexcept{return 1;}const char* runtime_thread_name()noexcept{return "test";}std::uint32_t runtime_dispatch_pc()noexcept{return 0x12345678u;}}
std::uint32_t rnd=0x9e376421;std::uint32_t rng(){rnd^=rnd<<13;rnd^=rnd>>17;rnd^=rnd<<5;return rnd;}
int main(){psprecomp::GuestMemory a,b;constexpr auto base=psprecomp::GuestMemory::kPhysicalBase;auto*ap=a.raw_pointer(base,a.size());auto*bp=b.raw_pointer(base,b.size());for(unsigned i=0;i<a.size();++i)ap[i]=bp[i]=rng();psp::v14bulk::enabled=psp::v14bulk::configured=true;std::uint64_t total=0;for(unsigned i=0;i<2000;++i){const auto src=base+rng()%0x100000u,dst=base+0x200000u+rng()%0x100000u,n=32u+rng()%4096;psprecomp::AllegrexContext c{};for(auto&g:c.gpr)g=rng();c.gpr[4]=dst;c.gpr[5]=src;c.gpr[6]=n;auto ref=c;for(unsigned j=0;j<n;++j)a.aot_store8(dst+j,a.aot_load8(src+j));ref.gpr[2]=dst;ref.gpr[4]=ref.gpr[6]=0xffffffffu;ref.gpr[5]=src+n;ref.gpr[7]=dst+n;ref.gpr[8]=0;if(!psp::v14bulk::try_copy(c,b)||c.gpr!=ref.gpr||std::memcmp(a.raw_pointer(dst,n),b.raw_pointer(dst,n),n))return 1;total+=n;}
 for(auto x:{0x08000001u,0x08804000u,0x09fffff0u,0x04000000u}){psprecomp::AllegrexContext c{};c.gpr[4]=x;c.gpr[5]=0x08000000u;c.gpr[6]=64;auto ref=c;if(psp::v14bulk::try_copy(c,b)||c.gpr!=ref.gpr)return 2;}
 std::cout<<"actual_GuestMemory_nonoverlap_copies=2000 exact_bytes="<<total<<" exact_registers=1 guarded_refusals=4 original_gameplay_validated=0\n";}
