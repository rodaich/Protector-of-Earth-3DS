#include "../runtime/ben10/psp_media_v15.hpp"
#include <cassert>
int main(){
    using namespace ben10::media_v15;
    for(bool full:{false,true})
        for(int u=-128;u<128;++u)
            for(int v=-128;v<128;++v) {
                const auto c=chroma(u,v,full);
                for(int y=0;y<256;++y) {
                    int l=full?y*256:std::max(0,y-16)*298;
                    assert(channel(l,c.r)==std::clamp((l+(full?359:409)*v+128)>>8,0,255));
                    assert(channel(l,c.g)==std::clamp((l-(full?88:100)*u-(full?183:208)*v+128)>>8,0,255));
                    assert(channel(l,c.b)==std::clamp((l+(full?454:516)*u+128)>>8,0,255));
                }
            }
}
