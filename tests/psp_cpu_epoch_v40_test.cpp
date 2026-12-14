#include "../runtime/ben10/psp_ge_v40.hpp"
#include "../runtime/ben10/psp_dispatch_v40.hpp"
#include "../runtime/ben10/psp_texture_identity_v36.hpp"
#include "psprecomp/guest_memory.hpp"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdlib>
#include <iostream>
#include <random>
namespace psprecomp {
std::int32_t runtime_thread_uid() noexcept{return 0;}
const char *runtime_thread_name() noexcept{return "test";}
std::uint32_t runtime_dispatch_pc() noexcept{return 0;}
}
int main(){
    using psprecomp::GuestMemory;
    constexpr std::uint32_t base=GuestMemory::kPhysicalBase+0x10000;
    GuestMemory m;
    auto f=m.aot_fast_view();
    auto token=[&](std::uint32_t addr=GuestMemory::kPhysicalBase+0x10000,std::size_t len=8192){return m.v40_texture_epoch(addr,len);};
    auto check=[&](auto fn){
        const auto before=token();assert(before);fn();
        const auto after=token();assert(after && before!=after && token()==after);
    };
    check([&]{m.store8(base,42);});
    check([&]{m.store16(base+4095,1);});
    check([&]{m.store32(base+4094,0x12345678);});
    check([&]{m.store_word_left(base+13,1);});
    check([&]{m.store_word_right(base+14,1);});
    check([&]{m.aot_store8(base+64,1);});
    check([&]{m.aot_store16(base+4095,2);});
    check([&]{m.aot_store32(base+4093,3);});
    check([&]{m.aot_store_word_left(base+101,3);});
    check([&]{m.aot_store_word_right(base+102,3);});
    check([&]{f.aot_store8(base+128,7);});
    check([&]{f.aot_store16(base+4095,9);});
    check([&]{f.aot_store32(base+4093,11);});
    check([&]{f.aot_store32((base+1024)|0x40000000u,13);});
    check([&]{std::array<std::uint8_t,32> a{};m.copy_in(base+4090,a);});
    check([&]{m.zero(base+4091,40);});
    check([&]{m.aot_copy_lz_match(base+17,base+16,400);});
    std::uint32_t word=0;
    assert(m.v40_ge_word(base+16,word)&&word==m.aot_load32(base+16));
    assert(m.v40_ge_word((base+16)|0x40000000u,word)&&word==m.aot_load32(base+16));
    assert(m.v40_ge_word(GuestMemory::kVramPhysicalBase,word)&&word==0);
    assert(!m.v40_ge_word(0x10000u,word));
    auto x=token(base,4096),y=token(base+4096,4096);
    f.aot_store32(base+4093,0x4321);
    assert(token(base,4096)!=x && token(base+4096,4096)!=y);
    x=token();m.store8(base+8192,1);assert(token()==x);
    assert(!token(GuestMemory::kVramPhysicalBase,16));
    assert(!token(base+32u*1024u*1024u,16));

    const auto* src=static_cast<const GuestMemory&>(m).raw_pointer(base,8192);
    assert(src && token());
    psp::v36::TextureIdentity id;id.set_budget(128*1024);
    psp::v36::TextureKey key{};key[0]=base;
    std::array<std::uint32_t,16> palette{};
    unsigned hashes=0;
    auto hash=[&]{++hashes;return static_cast<std::uint64_t>(src[0])+palette[0]+1;};
    auto sample=[&]{return id.get(key,src,8192,palette.data(),palette.size(),hash,token());};
    auto first=sample();
    for(unsigned i=0;i<128;++i)assert(sample()==first);
    assert(hashes==1 && id.stats().epoch_hits>=120 && id.stats().epoch_audit_failures==0);
    f.aot_store8(base,static_cast<std::uint8_t>(src[0]+1));assert(sample()!=first && hashes==2);
    palette[0]=99;sample();assert(hashes==3);
    auto* raw=m.raw_pointer(base+1024,4);assert(raw && token()==0);
    const auto hit_count=id.stats().epoch_hits;sample();raw[0]^=0xff;sample();
    assert(id.stats().epoch_hits==hit_count && hashes==4);
    assert(token(base+4096,4096)!=0);
    assert(!token(base|0x40000000u,4096));

    // Random store/token consistency for overlapping ranges and aliases.
    std::mt19937 rng(40);
    constexpr std::uint32_t range=base+0x10000;
    for(unsigned i=0;i<10000;++i){
        const auto offset=rng()%16381;
        const auto page=offset/4096;
        std::array<std::uint32_t,4> before{},after{};
        for(unsigned j=0;j<4;++j)before[j]=token(range+j*4096,4096);
        f.aot_store32(range+offset,static_cast<std::uint32_t>(rng()));
        for(unsigned j=0;j<4;++j)after[j]=token(range+j*4096,4096);
        for(unsigned j=0;j<4;++j)assert((after[j]!=before[j])==(j==page||j==(offset+3)/4096));
    }

    struct Tex{int value;};
    psp::v40::TextureFront<Tex> front;
    Tex t{1},u{2};auto a=key,b=key;b[8]=32;
    front.remember(a,&t);assert(front.find(a)==&t && !front.find(b));
    front.remember(b,&u);assert(front.find(b)==&u);
    front.clear();assert(!front.find(a)&&!front.find(b));
    using Fn=void(*)();
    psp::v40::DispatchCache<Fn> cache;
    Fn fn1=+[]{},fn2=+[]{};
    Fn current=fn1;unsigned resolutions=0;
    auto resolve=[&](std::uint32_t pc)->Fn{++resolutions;return pc==0x88u?current:nullptr;};
    assert(cache.get(0x88,resolve)==fn1&&cache.get(0x88,resolve)==fn1&&resolutions==1);
    assert(!cache.get(0x89,resolve)&&!cache.get(0x89,resolve)&&resolutions==3);
    current=fn2;cache.invalidate();assert(cache.get(0x88,resolve)==fn2);
    assert(cache.hits()==1 && cache.misses()==4);
    std::array<std::uint32_t,253> words{};
    std::vector<std::uint32_t> signature;
    for(auto& w:words)w=rng();
    auto emit=[&](auto&& part){return part(words.data(),37)&&part(words.data()+37,40)&&part(words.data()+77,176);};
    psp::v40::signature_build(signature,words.size(),emit);
    assert(psp::v40::signature_matches(signature,words.size(),emit));
    for(auto& w:words){w^=1;assert(!psp::v40::signature_matches(signature,words.size(),emit));w^=1;}
    assert(!psp::v40::signature_matches(signature,words.size()-1,emit));
    std::cout<<"V40 exact memory, 10000 writes, textures, AOT cache, signature: PASS; epoch avoided="
             <<id.stats().epoch_bytes_avoided<<" bytes\n";
}
