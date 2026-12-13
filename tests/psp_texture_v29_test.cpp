#define PSP_GE_V29 1
#include "../runtime/ben10/psp_texture_v26.hpp"
#include "../runtime/ben10/psp_ge_v25.hpp"
#include "../runtime/ben10/psp_shade_v29.hpp"
#include <cassert>
#include <iostream>
using namespace ben10::v26;
int main(){
    for(unsigned f:{0u,3u,0x100u,0x103u})for(unsigned a=0;a<256;++a)for(unsigned b=0;b<256;++b){
        Rgba c{255,255,255,static_cast<std::uint8_t>(a)},t{13,197,251,static_cast<std::uint8_t>(b)},out{};
        assert(ben10::v29::shade_shortcut(f,c,t,out));
        const unsigned expected=(f&0x100u)?((f&7u)==3u?b:a*b/255u):a;
        assert(out[0]==t[0]&&out[1]==t[1]&&out[2]==t[2]&&out[3]==expected);
    }
    Rgba r{};
    assert(!ben10::v29::shade_shortcut(0x10000u,{255,255,255,255},r,r));
    assert(!ben10::v29::shade_shortcut(0u,{1,2,3,4},r,r));
    TextureCache a,b;b.dense_enabled=false;
    std::array<std::uint8_t,16384> bytes{};
    std::array<Rgba,256> palette{};
    Layout l{128,128,128,5,8,false};
    for(unsigned i=0;i<bytes.size();++i)bytes[i]=i^(i>>7);
    for(unsigned phase=0;phase<4;++phase){
        if(phase==2)bytes[0]^=255;
        if(phase==3)palette[1][0]^=255;
        auto *ae=a.prepare(bytes.data(),bytes.size(),l,palette);
        auto *be=b.prepare(bytes.data(),bytes.size(),l,palette);
        assert(ae&&be&&ae->dense_active);
        for(unsigned pass=0;pass<3;++pass)
            for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){
                auto f=[&]{return Rgba{bytes[y*128+x],palette[1][0],2,3};};
                assert(a.sample(*ae,x,y,f)==b.sample(*be,x,y,f));
            }
    }
    assert(a.dense_misses==3*16384 && a.dense_hits==9*16384);
    assert(a.stats.decoded<b.stats.decoded);
    assert(a.stats.reused_draws==1);
    l.height=256;
    auto *large=a.prepare(bytes.data(),bytes.size(),l,palette);
    assert(large&&!large->dense_active);
    ben10::v25::SelectiveSync p;p.enabled=true;
    ben10::v25::Target x{0x04000000,512,3},y{0x04088000,512,3};
    assert(p.observe(x)&&p.reject(y)&&p.reject(y));
    assert(p.pairs[0].count==2 && p.pairs[0].draw.matches(x) && p.pairs[0].display.matches(y));
    std::cout<<"V29 exact dense cache PASS: decoded="<<a.stats.decoded<<" sparse="<<b.stats.decoded<<"\n";
}
