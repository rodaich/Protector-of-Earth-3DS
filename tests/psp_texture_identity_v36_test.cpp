#include "../runtime/ben10/psp_texture_identity_v36.hpp"
#include "../runtime/ben10/psp_scanout_tile_v36.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <random>
#include <vector>
int main(){
    using namespace psp::v36;
    TextureIdentity memo;
    memo.set_budget(128u<<10);
    TextureKey k{};
    std::vector<std::uint8_t> raw(32768,0x21);
    std::array<std::uint32_t,256> palette{};
    unsigned calls=0;
    auto hash=[&]{
        ++calls;
        std::uint64_t h=0x9E3779B97F4A7C15ull;
        for(auto p:raw) {h=(h^p)*0x100000001B3ull; h^=h>>29;}
        for(auto c:palette) {h=(h^c)*0x100000001B3ull; h^=h>>29;}
        return h;
    };
    auto get=[&]{return memo.get(k,raw.data(),raw.size(),palette.data(),palette.size(),hash);};
    auto a=get();
    assert(a==get() && calls==1);
    raw.back()^=1;
    assert(a!=get() && calls==2);
    auto b=get();
    palette[255]=42;
    assert(b!=get() && calls==3);
    k[8]=1;
    get(); assert(calls==4);
    const auto first=memo.stats();
    for(unsigned i=0;i<300;++i){k[0]=i+1;get();assert(memo.stats().resident_bytes<=memo.stats().budget);}
    assert(memo.stats().evictions>0);
    memo.set_budget(0); get(); assert(memo.stats().resident_bytes==0);
    assert(memo.stats().bypasses>0);
    assert(first.hits>=2);
    // Span equivalence for admitted regular and swizzled GS formats.
    constexpr unsigned bits[]{16,16,16,32,4,8,16,32};
    for(unsigned f=0;f<8;++f) for(unsigned w=8;w<=512;w*=2)
        for(unsigned h=8;h<=512;h*=2) for(unsigned s:{w,w*2}) for(bool sw:{false,true}){
            auto n=texture_span(w,h,s,f,sw);
            if(!n)continue;
            unsigned row=s*bits[f]/8, x=(w-1)*bits[f]/8, y=h-1;
            unsigned reference=(sw?((y/8)*(row/16)+x/16)*128+(y%8)*16+x%16:y*row+x)+std::max(1u,bits[f]/8);
            assert(n==reference);
        }
    assert(!texture_span(0,512,512,0,false));
    assert(!texture_span(512,512,64,0,false));
    assert(!texture_span(512,512,512,8,false));
    // Synthetic scanout byte-for-byte comparison across padded strides, formats
    // and null pointers. The untouched area must remain unchanged too.
    std::mt19937 rng(36);
    std::vector<std::uint32_t> result(512*512),ref(result.size());
    for(unsigned stride:{480,512,640})for(unsigned bpp:{2,4}) for(bool null:{false,true}) {
        std::vector<std::uint8_t> input(stride*272*bpp);
        for(auto& e:input)e=static_cast<std::uint8_t>(rng());
        std::fill(result.begin(),result.end(),0xBADC0DEu);ref=result;
        auto read16=[](std::uint16_t p){return std::uint32_t(p&255)|std::uint32_t(p>>8)<<8|0x420000u;};
        tile_scanout(result.data(),null?nullptr:input.data(),stride,bpp,read16);
        for(unsigned y=0;y<272;++y)for(unsigned x=0;x<480;++x){
            unsigned ty=511-y;
            unsigned m=(x&1)|((ty&1)<<1)|((x&2)<<1)|((ty&2)<<2)|((x&4)<<2)|((ty&4)<<3);
            unsigned i=((ty>>3)*64+(x>>3))*64+m;
            auto* p=input.data()+(y*stride+x)*bpp;
            std::uint32_t rgba=null?0u:bpp==4?std::uint32_t(p[0])|(std::uint32_t(p[1])<<8)|(std::uint32_t(p[2])<<16):read16(p[0]|(p[1]<<8));
            ref[i]=__builtin_bswap32(rgba|0xFF000000u);
        }
        assert(ref==result);
    }
    // Workload with 24 unchanged 32 KiB textures for 180 frames.
    TextureIdentity stable;stable.set_budget(2u<<20);
    std::vector<std::vector<std::uint8_t>> tex(24,std::vector<std::uint8_t>(32768));
    for(auto& t:tex)for(auto& v:t)v=static_cast<std::uint8_t>(rng());
    unsigned baseline_calls=0;
    const auto start=std::chrono::steady_clock::now();
    std::uint64_t ref_sum=0, opt_sum=0;
    auto calc=[&](const std::vector<std::uint8_t>& t){++baseline_calls;std::uint64_t h=1;for(auto v:t)h=(h^v)*0x100000001b3ull;return h;};
    for(unsigned f=0;f<180;++f)for(auto& t:tex)ref_sum+=calc(t);
    auto mid=std::chrono::steady_clock::now();
    for(unsigned f=0;f<180;++f)for(unsigned j=0;j<tex.size();++j){
        TextureKey key{};key[0]=j+100;
        opt_sum+=stable.get(key,tex[j].data(),tex[j].size(),nullptr,0,[&]{return calc(tex[j]);});
    }
    auto end=std::chrono::steady_clock::now();
    assert(ref_sum==opt_sum);
    assert(stable.stats().hits>4000 && stable.stats().hashes<100);
    std::printf("V36 synthetic texture check: hashes 4320 -> %llu, hits=%llu, original=%lld us, memo=%lld us; scanout exact\n",
      (unsigned long long)stable.stats().hashes,(unsigned long long)stable.stats().hits,
      (long long)std::chrono::duration_cast<std::chrono::microseconds>(mid-start).count(),
      (long long)std::chrono::duration_cast<std::chrono::microseconds>(end-mid).count());
}
