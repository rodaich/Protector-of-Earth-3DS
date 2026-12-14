#include "../runtime/ben10/psp_hot_v41.hpp"
#include "../runtime/ben10/psp_render_scale_v42.hpp"
#include "../runtime/ben10/psp_exact_compare_v41.hpp"
#include <cassert>
#include <random>
#include <array>
#include <iostream>
int main() {
    using namespace psp::v41;
    static_assert(psp::v42::physical_size(false)==512 && psp::v42::physical_size(true)==256);
    static_assert(psp::v42::upper(480,true)==240 && psp::v42::upper(272,true)==136);
    for(unsigned i=0;i<=1024;++i){
        assert(psp::v42::lower(i,false)==i && psp::v42::upper(i,false)==i);
        assert(psp::v42::lower(i,true)<=psp::v42::upper(i,true));
        assert(psp::v42::upper(i,true)<=256);
        if(i<512)assert(psp::v42::lower(i,true)<psp::v42::upper(i+1,true));
    }
    for(unsigned op=0;op<256;++op) {
        const bool expected=op==0x12||(op>=0x15&&op<=0x29)||(op>=0x42&&op<=0xc3)||(op>=0xc5&&op<=0xe9);
        assert(plain_register(op)==expected);
    }
    for(unsigned op:{0x00,0x01,0x02,0x04,0x08,0x0a,0x0b,0x0c,0x0e,0x0f,0x13,0x14,0x2a,0x2b,0x3a,0x3b,0x3c,0x3d,0x3e,0x3f,0x40,0x41,0xc4,0xea})
        assert(!plain_register(op));
    alignas(16) std::array<std::uint8_t,1024> a{},b{};
    std::mt19937 rng(41);
    for(auto& x:a)x=static_cast<std::uint8_t>(rng());
    b=a;
    unsigned checks=0;
    for(unsigned i=0;i<16;++i)for(unsigned n=0;n<512;++n){
        assert(equal_bytes(a.data()+i,b.data()+i,n));
        if(n){const auto k=i+rng()%n;b[k]^=1;assert(!equal_bytes(a.data()+i,b.data()+i,n));b[k]^=1;}
        ++checks;
    }
    assert(degenerate(1,1,2)&&degenerate(1,2,1)&&degenerate(2,1,1)&&!degenerate(1,2,3));
    TimedPc p;
    assert(!p.sample());p.enabled=true;
    for(int i=0;i<255;++i)assert(!p.sample());
    assert(p.sample());
    p.note(0x08800000,1000);p.note(0x08800000,2000);
    bool verified=false;for(auto& e:p.entries)if(e.pc==0x08800000){assert(e.samples==2&&e.ns==3000);verified=true;}
    assert(verified);
    profile.enabled=true;
    {GeScope outer;outer.plain=3;{GeScope inner;inner.plain=2;}}
    assert(profile.ge_pumps==1&&profile.ge_depth==0&&profile.plain_commands==5);
    std::cout<<"V41 register whitelist, "<<checks<<" exact comparison spans, timed profile and degenerate checks PASS\n";
}
