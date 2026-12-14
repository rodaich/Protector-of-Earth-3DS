#include "../runtime/ben10/psp_gpu_geometry_v38.hpp"
#include <cassert>
#include <vector>
#include <random>
#include <memory>
#include <cstdio>
int main(){
    namespace s=psp::v35;namespace m=psp::v38;
    auto cache=std::make_unique<m::LargeGeometry>();
    std::vector<std::uint8_t> arena(s::expanded_bytes,0xA5);
    std::array<std::uint8_t,m::max_raw> raw{};
    unsigned decodes=0;
    s::Key k{0x08808000,0x100,32,0,1152};
    auto decode=[&](std::uint8_t* out){++decodes;std::memcpy(out,raw.data(),k.count*36);};
    assert(cache->get(k,raw.data(),arena.data(),36,decode)==s::invalid);
    cache->begin_submission();
    auto a=cache->get(k,raw.data(),arena.data(),36,decode);
    assert(a>=s::ResidentGeometry::used_end()&&a%36==0&&a+1152<=arena.size());
    assert(cache->get(k,raw.data(),arena.data(),36,decode)==a&&decodes==1);
    raw[1151]=1;
    auto b=cache->get(k,raw.data(),arena.data(),36,decode);
    assert(b!=a&&b!=s::invalid&&arena[a+1151]==0&&arena[b+1151]==1);
    raw[0]=2;
    auto c=cache->get(k,raw.data(),arena.data(),36,decode);
    raw[0]=3;
    auto d=cache->get(k,raw.data(),arena.data(),36,decode);
    raw[0]=4;
    assert(c!=s::invalid&&d!=s::invalid);
    assert(cache->get(k,raw.data(),arena.data(),36,decode)==s::invalid);
    assert(arena[c]==2&&arena[d]==3);
    cache->flush_dirty([&](std::uint32_t at,std::uint32_t n){assert(at>=s::ResidentGeometry::used_end()&&at+n<=arena.size());});
    cache->begin_submission();
    auto e=cache->get(k,raw.data(),arena.data(),36,decode);
    assert(e!=s::invalid&&arena[e]==4);
    k.count=16;k.size=1088;
    auto skin=cache->get(k,raw.data(),arena.data(),68,[](std::uint8_t*p){std::memset(p,0x77,16*68);});
    assert(skin!=s::invalid&&skin%68==0&&skin+16*68<=arena.size()&&skin!=e);
    k.count=17;assert(cache->get(k,raw.data(),arena.data(),68,decode)==s::invalid);
    k.count=33;assert(cache->get(k,raw.data(),arena.data(),36,decode)==s::invalid);
    // Stress collisions and pinning; preserve every byte of V35's region.
    std::mt19937 rng(38);
    for(unsigned epoch=0;epoch<100;++epoch){
        cache->flush_dirty([&](std::uint32_t at,std::uint32_t n){assert(at>=s::ResidentGeometry::used_end()&&at+n<=arena.size());});
        cache->begin_submission();
        std::vector<std::pair<std::uint32_t,std::uint8_t>> pins;
        for(unsigned i=0;i<1000;++i){
            k.address=0x08810000+static_cast<std::uint32_t>(rng()%150)*16;
            k.count=9+rng()%24;k.size=k.count*36;
            raw.fill(static_cast<std::uint8_t>(rng()%8));
            auto at=cache->get(k,raw.data(),arena.data(),36,decode);
            if(at!=s::invalid){assert(at%36==0&&at/36<65536&&arena[at]==raw[0]);pins.push_back({at,raw[0]});}
        }
        for(auto [at,v]:pins)assert(arena[at]==v);
    }
    for(std::size_t i=0;i<s::ResidentGeometry::used_end();++i)assert(arena[i]==0xA5);
    auto t=cache->stats();
    assert(t.hits>0&&t.blocked>0&&t.bytes_reused>0);
    std::printf("V38 medium pool fence/ownership: candidates=%llu hits=%llu blocked=%llu reused=%llu\n",
      (unsigned long long)t.candidates,(unsigned long long)t.hits,(unsigned long long)t.blocked,(unsigned long long)t.bytes_reused);
}
