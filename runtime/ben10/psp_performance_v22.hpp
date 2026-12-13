#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
#include <new>
namespace ben10::v22 {
// A screen is unchanged only if every source byte and its layout match the
// last actually presented software frame. No hash collisions or guessed
// "static menu" state. Budget limited to ~0.55 MiB including PSP row padding.
class ScanoutMemo {
    std::vector<std::uint8_t> prior_;
    unsigned stride_{},format_{};
    bool valid_{},disabled_{};
public:
    static constexpr std::size_t max_bytes=512u*272u*4u;
    void invalidate() noexcept { valid_=false; }
    bool same(const std::uint8_t* p,std::size_t n,unsigned stride,unsigned format) const noexcept {
        return valid_ && p && n==prior_.size() && stride==stride_ && format==format_ &&
            std::memcmp(p,prior_.data(),n)==0;
    }
    bool remember(const std::uint8_t* p,std::size_t n,unsigned stride,unsigned format) {
        valid_=false;
        if(disabled_ || !p || !n || n>max_bytes) return false;
        try { prior_.resize(n); }
        catch(const std::bad_alloc&) { disabled_=true; return false; }
        std::memcpy(prior_.data(),p,n);
        stride_=stride;format_=format;valid_=true;return true;
    }
};
// Numeric pointer interval comparisons are used only for already verified
// contiguous memory views. Unknown, null, empty or overflowing spans fail closed.
inline bool disjoint(const void* a,std::size_t an,const void* b,std::size_t bn) {
    if(!a || !b || !an || !bn) return false;
    const auto x=reinterpret_cast<std::uintptr_t>(a),y=reinterpret_cast<std::uintptr_t>(b);
    if(an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y) return false;
    return x+an<=y || y+bn<=x;
}
struct TexelMemo {
    using Rgba=std::array<std::uint8_t,4>;
    static constexpr std::size_t slots=256;
    std::array<std::uint32_t,slots> tags{};
    std::array<Rgba,slots> colors{};
    bool enabled{};
    std::uint32_t hits{},misses{};
    template<class Fetch> Rgba get(unsigned x,unsigned y,Fetch fetch) {
        if(!enabled || x>=1024 || y>=1024) return fetch();
        const auto tag=1u+x+(y<<10u);
        const auto slot=(x+(y*37u))&(slots-1u);
        if(tags[slot]==tag) {++hits;return colors[slot];}
        ++misses;tags[slot]=tag;return colors[slot]=fetch();
    }
};
}
