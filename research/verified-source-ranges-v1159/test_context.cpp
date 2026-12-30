#include "psp_source_range_proof_v1159.hpp"
#include "psp_ge_read_snapshot_v113.hpp"
#include <array>
#include <cassert>
int main(){
 constexpr uint32_t base=0x08801000;
 struct M{std::array<uint8_t,256>bytes{};mutable unsigned reads{};const uint8_t*raw_pointer(uint32_t a,size_t n)const{++reads;return a>=base&&uint64_t(a-base)+n<=bytes.size()?bytes.data()+a-base:nullptr;}} mem;
 for(unsigned i=0;i<256;++i)mem.bytes[i]=i;
 std::array<uint8_t,64>source{};for(unsigned i=0;i<64;++i)source[i]=i;std::array<uint8_t,64>bad{};bad.fill(9);
 psp::v1159::Context<M> c;c.begin(mem);psp::v113::ReadSnapshot p(32u<<20,4096);
 assert(p.add(base,64)&&p.add(base+128,64)&&p.prepare_parallel_seal(true));
 p.select_parallel_atlas944(true,&c,&psp::v1159::Context<M>::callback,[&](auto a,auto n)->const uint8_t*{if(a==base){c.add(a,n,source.data());return source.data();}return bad.data();});
 auto copy=[&](auto a,auto n,auto out){memcpy(out,mem.bytes.data()+a-base,n);return true;};
 assert(p.copy_parallel_partition(0,p.planned_bytes(),copy));auto z=p.finalize_parallel_atlas944(copy);assert(z.ok&&z.matches==1&&z.failed==1&&z.skipped_bytes==64&&z.fallback_bytes==64);
 assert(mem.reads==1&&p.finish_parallel_seal(true));assert(p.raw_pointer(base,64)==source.data());assert(memcmp(p.raw_pointer(base+128,64),mem.bytes.data()+128,64)==0);
 c.begin(mem);c.add(base+128,64,bad.data());c.add(base,64,source.data());assert(c.raw(base,64)==mem.bytes.data()); // wrong order revokes context
 puts("Verified immutable view serves exact source; unverified slice compares actual live bytes and falls back; no snapshot ABI change. PASS");
}
