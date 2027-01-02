#include "bulk_vram.hpp"
#include "target_run.hpp"
#include <vector>
#include <iostream>
#include <cstring>
namespace psprecomp {std::int32_t runtime_thread_uid()noexcept{return 1;}const char* runtime_thread_name()noexcept{return "test";}std::uint32_t runtime_dispatch_pc()noexcept{return 0x12345678u;}}
struct Target{std::uint32_t address{},length{};std::uint64_t seq{};bool operator==(const Target&)const=default;};
struct Tracker{std::vector<Target> targets;std::uint64_t seq{};void byte(std::uint32_t a){for(auto&t:targets)if(a>=t.address&&a<std::uint64_t(t.address)+t.length){t.seq=++seq;return;}}void run(std::uint32_t a,std::uint32_t n){psp::v13bulk::target_run(targets,seq,a,n,[](const Target&t){return t.length;},[](Target&t,std::uint64_t x){t.seq=x;});}bool operator==(const Tracker&)const=default;};
std::uint32_t rnd=0x123bb90au;std::uint32_t rng(){rnd^=rnd<<13;rnd^=rnd>>17;rnd^=rnd<<5;return rnd;}
bool stats(const psprecomp::GuestMemory::VramWrites&a,const psprecomp::GuestMemory::VramWrites&b){return a.operations==b.operations&&a.bytes==b.bytes&&a.changed==b.changed&&a.color==b.color&&a.depth==b.depth&&a.minimum==b.minimum&&a.maximum==b.maximum&&a.first_pc==b.first_pc&&a.first_address==b.first_address;}
int main(){for(unsigned i=0;i<100000;++i){Tracker a,b;a.seq=rng();for(unsigned j=0,n=rng()%8;j<n;++j)a.targets.push_back({rng()%1000,rng()%300,rng()});b=a;auto start=rng()%1200,n=rng()%1000;for(unsigned j=0;j<n;++j)a.byte(start+j);b.run(start,n);if(a!=b)return 1;}
 psprecomp::GuestMemory a,b;Tracker ta,tb;const auto base=psprecomp::GuestMemory::kVramPhysicalBase;ta.targets={{base+10,800,0},{base+512,4096,0},{base+2048,64000,0},{base+65536,60000,0}};tb=ta;
 a.vram_write_observer=[&](std::uint32_t x,std::size_t n){if(n!=1)std::abort();ta.byte(x);};b.vram_write_observer=[&](std::uint32_t x,std::size_t n){if(n!=1)std::abort();tb.byte(x);};psp::v13bulk::enabled=psp::v13bulk::configured=true;psp::v13bulk::run_observer=[&](std::uint32_t x,std::size_t n){tb.run(x,n);};
 std::uint64_t total=0;for(unsigned i=0;i<2000;++i){auto addr=base+rng()%125000,n=64+rng()%2048,value=rng();auto kind=static_cast<psprecomp::GuestMemory::VramWriteKind>(rng()%3);a.set_vram_write_kind(kind);b.set_vram_write_kind(kind);psprecomp::AllegrexContext ctx{};for(auto&v:ctx.gpr)v=rng();ctx.gpr[4]=addr;ctx.gpr[5]=value;ctx.gpr[6]=n;auto ref=ctx;
 for(unsigned j=0;j<n;++j)a.aot_store8(addr+j,static_cast<std::uint8_t>(value));ref.gpr[6]=ref.gpr[7]=0xffffffffu;ref.gpr[8]=addr+n;ref.gpr[9]=0;
 if(!psp::v13bulk::try_fill(ctx,b)||ctx.gpr!=ref.gpr||!stats(a.vram_writes(),b.vram_writes())||ta!=tb||std::memcmp(a.raw_pointer(addr,n),b.raw_pointer(addr,n),n))return 2;total+=n;}
 if(std::memcmp(a.raw_pointer(base,psprecomp::GuestMemory::kVramSize),b.raw_pointer(base,psprecomp::GuestMemory::kVramSize),psprecomp::GuestMemory::kVramSize))return 3;
 std::cout<<"target_partitions=100000 actual_guest_memory_fills=2000 exact_bytes="<<total<<" exact_stats=1 exact_registers=1 exact_target_sequences=1 original_gameplay_validated=0\n";}
