#include "../runtime/ben10/psp_dispatch_v40.hpp"
#include "../runtime/ben10/psp_hot_v41.hpp"
#include <cassert>
#include <vector>
#include <array>
#include <iostream>
using Fn=void(*)();
static void fn1(){}
static void fn2(){}
int main() {
    psp::v40::DispatchCache<Fn,1> d;
    unsigned calls=0;
    auto resolve=[&](uint32_t pc)->Fn{++calls;return pc==4?fn1:pc==8?fn2:nullptr;};
    for(int i=0;i<1000;++i){assert(d.get(4,resolve)==fn1);assert(d.get(8,resolve)==fn2);}
#ifdef PSP_GE_V45
    assert(calls==2&&d.hits()==1998u&&d.misses()==2u);
#else
    assert(calls==2000);
#endif
    d.invalidate(); assert(d.get(4,resolve)==fn1);
    assert(d.get(12,resolve)==nullptr); assert(d.get(12,resolve)==nullptr);
    auto before=calls;
    d.invalidate(); assert(d.get(4,resolve)==fn1&&calls==before+1);
    std::array<uint32_t,6> input{0x12010203,0x15000001,0x4200ff00,0x04000042,0x15000002,0x0c000000};
    auto* bytes=reinterpret_cast<const uint8_t*>(input.data());
    std::vector<std::pair<uint32_t,uint32_t>> seen;
    auto apply=[&](uint32_t op,uint32_t arg){seen.emplace_back(op,arg);};
    assert(psp::v41::v45_plain_run(bytes,6,apply)==3);
    assert(seen.size()==3&&seen.back().first==0x42&&seen.back().second==0xff00);
    seen.clear();assert(psp::v41::v45_plain_run(bytes,2,apply)==2); // caller's stall/budget bound
    seen.clear();assert(psp::v41::v45_plain_run(bytes+12,3,apply)==0&&seen.empty());
    assert(psp::v41::v45_plain_run(nullptr,32,apply)==0);
    std::cout<<"dispatch collision/invalidation and GE boundaries passed\n";
}
