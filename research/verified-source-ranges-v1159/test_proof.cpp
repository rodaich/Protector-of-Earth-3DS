#include "psp_source_range_proof_v1159.hpp"
#include "psp_atlas_page_watch_v946.hpp"
#include <vector>
#include <cassert>
int main(){
 using W=psp::v946::Watch<0x10000,16384>;W w;psp::v1159::RangeProof<W> p;p.mode=2;
 struct M{std::vector<uint8_t>data;const uint8_t*raw_pointer(uint32_t a,size_t n)const{if(a<0x08010000||uint64_t(a-0x08010000)+n>data.size())return nullptr;return data.data()+a-0x08010000;}}original{std::vector<uint8_t>(16384,7)};
 struct A{const M&d;uint32_t guest_region_begin()const{return 0x08010000;}uint32_t guest_region_end()const{return 0x08014000;}const uint8_t*region_source(uint32_t a,size_t n)const{return d.raw_pointer(a,n);}}a{original};
 M live=original;auto*src=a.region_source(0x08011000,4096);
 for(unsigned i=0;i<100;++i){auto q=p.select(live,w,a,0x08011000,4096,src);assert(q.source==src&&q.owner_exact);}
 assert(p.stats().misses==1&&p.stats().trusted>90&&p.stats().owner_compares<5);
 live.data[4096+17]^=1;w.fast<1>(0x11000+17);assert(!p.select(live,w,a,0x08011000,4096,src).source);
 for(unsigned j=0;j<10;++j)assert(!p.select(live,w,a,0x08011000,4096,src).source);
 live.data[4096+17]^=1;w.fast<1>(0x11000+17);assert(p.select(live,w,a,0x08011000,4096,src).owner_exact);
 w.expose(0x11000,4096);auto q=p.select(live,w,a,0x08011000,4096,src);assert(q.source==src&&!q.owner_exact);
 auto bad=p.select(live,w,a,0x08011000,4096,src+1);assert(bad.source==src+1&&!bad.owner_exact);
 p.report(stdout);
}
