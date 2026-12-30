#include "psp_source_watch_shadow_v1157.hpp"
#include "psp_atlas_page_watch_v946.hpp"
#include <vector>
#include <cassert>
int main(){
 using W=psp::v946::Watch<0x10000,16384>;W w;psp::v1157::Shadow<W> s;
 struct M{std::vector<uint8_t>data;const uint8_t*raw_pointer(uint32_t a,size_t n)const{if(a<0x08010000||uint64_t(a-0x08010000)+n>data.size())return nullptr;return data.data()+a-0x08010000;}}m{std::vector<uint8_t>(16384,7)};
 struct A{const M&d;uint32_t guest_region_begin()const{return 0x08010000;}uint32_t guest_region_end()const{return 0x08014000;}const uint8_t*region_source(uint32_t a,size_t n)const{return d.raw_pointer(a,n);}}a{m};
 M live=m;
 for(unsigned i=0;i<100;++i)s.observe(live,w,a,0x08011000,4096);
 assert(s.stats().predicted==100&&s.stats().page_reads==1&&s.stats().false_positive==0);
 live.data[4096+17]^=1;w.fast<1>(0x11000+17);s.observe(live,w,a,0x08011000,4096);assert(s.stats().predicted==100);
 live.data[4096+17]^=1;w.fast<1>(0x11000+17);s.observe(live,w,a,0x08011000,4096);assert(s.stats().predicted==101);
 w.expose(0x11000,4096);s.observe(live,w,a,0x08011000,4096);assert(s.stats().predicted==101&&s.stats().exposed==1);
 // Deliberately untracked write must be caught by independent shadow audit.
 s.observe(live,w,a,0x08012000,4096);live.data[8192]^=1;s.observe(live,w,a,0x08012000,4096);assert(s.stats().false_positive==1&&s.stats().range_mismatch==1);
 s.report(stdout);
}
