#include "../runtime/ben10/psp_texture_v26.hpp"
#include <cassert>
#include <iostream>
using namespace ben10::v26;
int main(){
    TextureCache cache;
    std::array<std::uint8_t,64> data{};
    std::array<Rgba,256> palette{};
    Layout l{8,8,8,5,8,false};
    auto get=[&](auto *e,unsigned x,unsigned y){
        assert(e);return cache.sample(*e,x,y,[&]{ return Rgba{data[y*8+x],2,3,4};});};
    auto *a=cache.prepare(data.data(),data.size(),l,palette);
    assert(get(a,0,0)[0]==0);
    assert(get(a,0,0)[0]==0);
    assert(cache.stats.hits==1&&cache.stats.decoded==1);
    auto *b=cache.prepare(data.data(),data.size(),l,palette);
    assert(a==b&&cache.stats.reused_draws==1);
    get(b,0,0);assert(cache.stats.hits==2);
    data[0]=42;
    b=cache.prepare(data.data(),data.size(),l,palette);
    assert(get(b,0,0)[0]==42&&cache.stats.decoded==2);
    palette[0][0]=1;
    b=cache.prepare(data.data(),data.size(),l,palette);
    get(b,0,0);assert(cache.stats.decoded==3);
    l.swizzled=true;
    b=cache.prepare(data.data(),data.size(),l,palette);
    get(b,0,0);assert(cache.stats.decoded==4);
    assert(!cache.prepare(data.data(),TextureCache::source_limit+1,l,palette));
    cache.enabled=false;
    assert(!cache.prepare(data.data(),data.size(),l,palette));
    std::cout<<"V26 exact texture cache PASS\n";
}
