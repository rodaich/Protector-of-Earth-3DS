#pragma once
#include <cstdint>
namespace psp::v533 {
// Pure diagnostic: predict compact strip indices from original non-indexed
// strip spans only. No GPU data/state or submitted primitives are changed.
struct Stats {
    std::uint64_t batches{},all_strip_multi{},eligible{},logical_words{},strip_words{},avoided_words{},rejected{},single{},other{};
};
struct Census {
    Stats stats{};
    std::uint32_t logical{},compact{},spans{};
    bool valid{true};
    void reset() noexcept {logical=compact=spans=0;valid=true;}
    void note(bool strip,unsigned base,unsigned n,unsigned prior) noexcept {
        if(prior==0)reset();
        if(!valid||!strip||n<3||base>65535u||n>65536u-base||prior!=logical){valid=false;return;}
        const auto extra=(spans?2u+(compact&1u):0u);
        logical+=(n-2u)*3u;compact+=n+extra;++spans;
    }
    void other_draw() noexcept {valid=false;}
    void flush(unsigned total) noexcept {
        if(!total){reset();return;}
        ++stats.batches;
        if(!valid||logical!=total){++stats.other;reset();return;}
        if(spans<2){++stats.single;reset();return;}
        ++stats.all_strip_multi;
        if(compact<logical){++stats.eligible;stats.logical_words+=logical;stats.strip_words+=compact;stats.avoided_words+=logical-compact;}
        else ++stats.rejected;
        reset();
    }
};
// Test-only reference emitter. Insert two degenerate connectors plus one
// parity duplicate iff previous index count is odd. First real triangle of
// each span starts at an even index, preserving the original winding,
// including provoking-last vertex. Caller must precheck capacity.
inline unsigned append(std::uint16_t* out,unsigned used,unsigned base,unsigned n) noexcept {
    if(used){const auto last=out[used-1];const auto first=static_cast<std::uint16_t>(base);const bool odd=used&1u;out[used++]=last;out[used++]=first;if(odd)out[used++]=first;}
    for(unsigned i=0;i<n;++i)out[used++]=static_cast<std::uint16_t>(base+i);
    return used;
}
}
