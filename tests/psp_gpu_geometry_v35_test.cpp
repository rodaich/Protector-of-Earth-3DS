#include "../runtime/ben10/psp_gpu_geometry_v35.hpp"
#include <cassert>
#include <memory>
#include <vector>
#include <random>
#include <cstdio>
int main() {
    using namespace psp::v35;
    auto cache=std::make_unique<ResidentGeometry>();
    std::vector<std::uint8_t> arena(expanded_bytes,0);
    std::array<std::uint8_t,max_raw> bytes{};
    unsigned decode_calls=0;
    auto decode=[&](std::uint8_t* p){++decode_calls; std::memcpy(p,bytes.data(),4*36);};
    Key k{0x08800000,0x100,4,0,4*36};
    assert(cache->get(k,bytes.data(),arena.data(),36,decode)==invalid);
    cache->begin_submission();
    const auto a=cache->get(k,bytes.data(),arena.data(),36,decode);
    assert(a>=transient_bytes && a%36==0 && a+4*36<=expanded_bytes && decode_calls==1);
    assert(cache->get(k,bytes.data(),arena.data(),36,decode)==a && decode_calls==1);
    // Same guest address rewritten: allocate another slot, leave live bytes alone.
    bytes[0]=7;
    const auto b=cache->get(k,bytes.data(),arena.data(),36,decode);
    assert(b!=a && b!=invalid && arena[a]==0 && arena[b]==7);
    bytes[0]=8;
    assert(cache->get(k,bytes.data(),arena.data(),36,decode)==invalid);
    assert(arena[a]==0 && arena[b]==7); // both are still GPU-visible
    unsigned flushes=0;
    cache->flush_dirty([&](std::uint32_t start,std::uint32_t sz){
        ++flushes; assert(start<=a && start<=b && start+sz>=a+144 && start+sz>=b+144);
    });
    cache->flush_dirty([&](std::uint32_t,std::uint32_t){assert(false);});
    assert(flushes==1);
    cache->begin_submission();
    const auto c=cache->get(k,bytes.data(),arena.data(),36,decode);
    assert(c!=invalid && arena[c]==8);
    cache->begin_submission();
    assert(cache->get(k,bytes.data(),arena.data(),36,decode)==c);
    // Changes in vtype/material/vertex count cannot produce stale results.
    k.material=1;
    auto d=cache->get(k,bytes.data(),arena.data(),36,decode);
    assert(d!=invalid && d!=c);
    k.count=9; assert(cache->get(k,bytes.data(),arena.data(),36,decode)==invalid);
    // Skinned/unskinned storage never overlaps, no 16-bit index overflow.
    k.count=4;
    auto skin=cache->get(k,bytes.data(),arena.data(),68,[&](std::uint8_t*p){std::memset(p,0x5a,4*68);});
    assert(skin>transient_bytes && skin%68==0 && skin/68<65536 && skin+272<=arena.size());
    // Fuzz repeated keys/data with epoch fencing. Check every admitted index
    // and retained content until the submission is fenced.
    std::mt19937 rng(135);
    for(unsigned epoch=0;epoch<100;++epoch){
        cache->flush_dirty([&](std::uint32_t at,std::uint32_t n){assert(at>=transient_bytes && at+n<=arena.size());});
        cache->begin_submission();
        std::vector<std::pair<std::uint32_t,std::uint8_t>> pinned;
        for(unsigned j=0;j<1000;++j){
            Key q{0x08810000u+static_cast<std::uint32_t>(rng()%500)*16u,0x100,4,0,144};
            bytes.fill(static_cast<std::uint8_t>(rng()%8));
            auto at=cache->get(q,bytes.data(),arena.data(),36,decode);
            if(at!=invalid){assert(at%36==0 && at/36<65536 && arena[at]==bytes[0]); pinned.push_back({at,bytes[0]});}
        }
        for(auto p:pinned) assert(arena[p.first]==p.second);
    }
    assert(cache->stats().hits>0 && cache->stats().blocked>0 && cache->stats().bytes_reused>0);
    std::printf("V35 exact GPU residence: hits=%llu misses=%llu blocked=%llu bytes_reused=%llu\n",
       (unsigned long long)cache->stats().hits,(unsigned long long)cache->stats().misses,
       (unsigned long long)cache->stats().blocked,(unsigned long long)cache->stats().bytes_reused);
}
