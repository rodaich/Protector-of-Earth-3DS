#ifdef PSP_GE_V53
#include "psp_v53.hpp"
#endif
#pragma once
#include <array>
#include <cstdint>
#include <cstdio>
#include <chrono>
#include <algorithm>
#include <cstring>
namespace psp::v41 {
inline std::uint64_t matrix_words{},layout_hits{},layout_misses{};
inline constexpr unsigned matrix_window(std::uint32_t pc,std::uint32_t stall,std::uint64_t budget) {
    if(pc>0xffffff7fu || !budget)return 0;
    unsigned words=budget<32u?static_cast<unsigned>(budget):32u;
    if(stall && stall>=pc && !(stall&3u))words=std::min<unsigned>(words,(stall-pc)/4u);
    return words;
}
template<class Index,class Version,class Decode>
inline unsigned matrix_run(const std::uint8_t* src,unsigned words,unsigned op,
        float* dst,unsigned length,Index& index,Version& version,std::uint32_t& last,Decode decode) {
    if(!src)return 0;
    unsigned i=0;
    for(;i<words;++i) {
        std::uint32_t word;
        std::memcpy(&word,src+i*4u,4);
        if((word>>24)!=op)break;
        last=word&0xffffffu;
        if(index<length) {
            const float value=decode(last);
            if(std::memcmp(&dst[index],&value,sizeof(float)))++version;
            dst[index]=value;
        }
        ++index;
    }
    return i;
}
// Only register-only commands whose original execute() has no switch case.
inline constexpr bool plain_register(unsigned op) noexcept {
    return op==0x12u || (op>=0x15u&&op<=0x29u) ||
        (op>=0x42u&&op<=0xC3u) || (op>=0xC5u&&op<=0xE9u);
}
#ifdef PSP_GE_V54
inline unsigned mixed_addresses{};
inline constexpr bool address54(unsigned op){return op<=2u||op==0x10u||op==0x13u||op==0x14u;}
#endif
// Only contiguous, little-endian words already validated by GuestMemory.
template<class Apply>
inline std::uint32_t v45_plain_run(const std::uint8_t* data,std::uint32_t words,Apply&& apply) {
    if(!data)return 0;
    std::uint32_t n=0;
    for(;n<words;++n) {
        std::uint32_t word=0;
        std::memcpy(&word,data+4u*n,4);
#ifdef PSP_GE_V54
        if(!plain_register(word>>24)&&!address54(word>>24))break;
#else
        if(!plain_register(word>>24))break;
#endif
        apply(word>>24,word&0xffffffu);
    }
    return n;
}
inline std::uint64_t now() noexcept {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
struct TimedPc {
    struct Entry{std::uint32_t pc{},samples{};std::uint64_t ns{};};
    std::array<Entry,2048> entries{};
    bool enabled{},time_ge{};
    std::uint32_t seq{},dropped{};
    std::uint64_t v45_bulk_commands{},ge_ns{},ge_pumps{},plain_commands{},clut_bulk{},clut_reuse{},degenerate{};
    unsigned ge_depth{};
    bool sample() noexcept {return enabled&&((++seq&255u)==0);}
    void note(std::uint32_t pc,std::uint64_t ns) noexcept {
        pc&=0x1fffffffu;
        if(pc<0x08000000u||pc>=0x0c000000u||(pc&3))return;
        auto& e=entries[((pc>>2)^(pc>>13))&(entries.size()-1)];
        if(e.samples&&e.pc!=pc){++dropped;return;}
        e.pc=pc;++e.samples;e.ns+=ns;
    }
    void write(std::FILE* f,const char* sha)const {
        std::fprintf(f,"PSP_HOT_PC_V24\nboot_sha256=%s\n",sha);
        // Weight by observed inclusive time, in microseconds, not call count.
        for(auto& e:entries)if(e.samples)
          std::fprintf(f,"%08lx %lu\n",(unsigned long)e.pc,(unsigned long)std::min<std::uint64_t>(0xffffffffu,std::max<std::uint64_t>(1,e.ns/1000)));
    }
};
inline TimedPc profile;
struct GeScope {
    bool outer;std::uint64_t start{};std::uint32_t plain{};
    GeScope():outer((profile.enabled||profile.time_ge)&&profile.ge_depth++==0u){if(outer)start=now();}
    ~GeScope(){profile.plain_commands+=plain;if(profile.enabled||profile.time_ge){--profile.ge_depth;if(outer){profile.ge_ns+=now()-start;++profile.ge_pumps;}}}
};
inline bool degenerate(std::uint16_t a,std::uint16_t b,std::uint16_t c) noexcept {return a==b||a==c||b==c;}
}
