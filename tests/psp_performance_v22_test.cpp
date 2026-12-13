#include "../runtime/ben10/psp_performance_v22.hpp"
#include <cassert>
#include <cstdio>
#include <random>
using namespace ben10::v22;
int main(){
    std::vector<std::uint8_t> a(512*272*4,27);
    ScanoutMemo m;
    assert(!m.same(a.data(),a.size(),512,3));
    assert(m.remember(a.data(),a.size(),512,3));
    assert(m.same(a.data(),a.size(),512,3));
    for(std::size_t i: {size_t(0),a.size()/2,a.size()-1}){
        a[i]^=1; assert(!m.same(a.data(),a.size(),512,3)); a[i]^=1;
    }
    assert(!m.same(a.data(),a.size(),512,2));
    assert(!m.same(a.data(),a.size(),480,3));
    m.invalidate();assert(!m.same(a.data(),a.size(),512,3));
    assert(!m.remember(a.data(),ScanoutMemo::max_bytes+1,512,3));
    assert(disjoint(a.data(),32,a.data()+32,32));
    assert(!disjoint(a.data(),33,a.data()+32,32));
    assert(!disjoint(nullptr,32,a.data(),32));
    TexelMemo memo; memo.enabled=true;
    auto color=[](unsigned x,unsigned y){return TexelMemo::Rgba{(uint8_t)x,(uint8_t)y,(uint8_t)(x^y),255};};
    std::uint64_t calls=0;
    for(unsigned j=0;j<4000;++j)for(unsigned x=0;x<16;++x){
        auto expected=color(x,j%4);
        for(unsigned z=0;z<4;++z)assert(memo.get(x,j%4,[&]{++calls;return expected;})==expected);
    }
    assert(memo.hits>200000 && calls==memo.misses);
    // Collision tests: tags must distinguish distinct x/y values.
    for(unsigned x=0;x<1024;++x)assert(memo.get(x,123,[&]{return color(x,123);})==color(x,123));
    memo.enabled=false;
    assert(memo.get(0,123,[]{return TexelMemo::Rgba{42,0,0,0};})[0]==42);
    std::printf("V22 exact scanout, overlap guard, texel memo PASS (repeated sample fetches=%llu)\n",(unsigned long long)calls);
}
