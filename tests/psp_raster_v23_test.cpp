#include "../runtime/ben10/psp_raster_v23.hpp"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
using namespace ben10::v23;
int main(){
    for(unsigned a=0;a<256;++a) for(unsigned s=0;s<256;++s) for(unsigned d=0;d<256;++d)
        assert(alpha_blend_channel(s,d,a)==std::clamp<int>((s*a)/255+(d*(255-a))/255,0,255));
    for(unsigned h:{1u,2u,16u,64u,1024u}) for(bool clamp:{false,true})
        for(int k=-12000;k<12000;++k){
            const float v=k/7.0f;int row;
            assert(texel_row(v,h,clamp,row));
            int i=static_cast<int>(std::floor(v));
            assert(row==(clamp?std::clamp(i,0,static_cast<int>(h)-1):static_cast<int>(static_cast<unsigned>(i)&(h-1))));
        }
    int r; assert(!texel_row(INFINITY,16,false,r));assert(!texel_row(NAN,16,false,r));
    assert(!texel_row(2147483648.0f,16,false,r));assert(!texel_row(0,0,false,r));
    SpriteRow cache; unsigned fetches=0,reused=0;
    for(int y=0;y<240;++y){
        int ty;assert(texel_row(y*0.25f,64,true,ty));
        auto shade=[&](unsigned x){return SpriteRow::Color{static_cast<unsigned char>(x),static_cast<unsigned char>(ty),23,255};};
        reused+=cache.prepare(ty,400,[&](unsigned x){++fetches;return shade(x);});
        for(unsigned x=0;x<400;++x) assert(cache.colors[x]==shade(x));
    }
    assert(reused==180 && fetches==24000);
    std::cout<<"V23 exact sprite row test: "<<fetches<<" shades vs 96000 reference; "<<reused<<" reused rows\n";
}
