#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstring>
namespace psp::v39 {
// Exact bounded front cache of index min/max; no sampled hashing.
class IndexRanges {
    struct Entry {std::uint32_t address{},count{},width{},lo{},hi{};bool valid{};std::array<std::uint8_t,512> bytes{};};
    std::array<Entry,64> entries_{};
public:
    std::uint64_t hits{},misses{},bypasses{};
    template<class Read> void range(std::uint32_t address,std::uint32_t count,std::uint32_t width,const std::uint8_t* raw,Read&& read,std::uint32_t& lo,std::uint32_t& hi){
        if(!count){lo=hi=0;return;}
        auto scan=[&]{lo=~0u;hi=0;for(std::uint32_t i=0;i<count;++i){const auto x=read(i);lo=std::min(lo,x);hi=std::max(hi,x);}};
        if(!raw||count>256||(width!=1&&width!=2)){++bypasses;scan();return;}
        const auto bytes=count*width;auto& e=entries_[((address>>2)^(count*0x9e3779b9u)^width)&63u];
        if(e.valid&&e.address==address&&e.count==count&&e.width==width&&!std::memcmp(e.bytes.data(),raw,bytes)){
            lo=e.lo;hi=e.hi;++hits;return;
        }
        ++misses;scan();e.address=address;e.count=count;e.width=width;e.lo=lo;e.hi=hi;e.valid=true;std::memcpy(e.bytes.data(),raw,bytes);
    }
};
// Canonical fragment state solely for the state translator (not draw order or
// full model uniform signature). Disabled fields cannot affect emitted state.
inline std::array<std::uint32_t,20> material_key(std::array<std::uint32_t,20> k){
    if(k[15]&1u){auto c=k[15]&0x701u;k.fill(0);k[15]=c;return k;}
    if(!k[16])k[0]=k[1]=0;
    else {k[0]&=0x10107u;if((k[0]&7u)!=2)k[1]=0;}
    if(!k[2])k[3]=0;else k[3]&=0x0000ffffu;
    if(!k[4])k[5]=k[6]=k[7]=0;
    if(!k[9])k[10]=k[11]=0;else {k[10]&=7u;k[11]&=1u;}
    if(!k[12]||k[17])k[12]=k[13]=k[14]=k[17]=0;else k[13]&=1u;
    k[15]=0;k[18]=k[19]=0; // separate scissor path
    return k;
}
constexpr unsigned env_index(std::uint32_t func) {return (func&7u)|((func&0x100u)?8u:0u)|((func&0x10000u)?16u:0u);}
constexpr std::uint32_t env_func(unsigned index){return (index&7u)|((index&8u)?0x100u:0u)|((index&16u)?0x10000u:0u);}
}
