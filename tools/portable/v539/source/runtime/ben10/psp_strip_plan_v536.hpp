#pragma once
#include "psp_strip_census_v533.hpp"
#include <array>
#include <cstdint>
#include <cstddef>
namespace psp::v536 {
// Bounded exact topology plan. It owns only scalar vertex spans, no guest
// pointers and no allocation. Always keep original expanded logical count
// for capacity checks. Unsupported/mixed batches can materialize the complete
// original triangle list before continuing.
struct Span {std::uint32_t base{},vertices{};};
class Plan {
    std::array<Span,64> spans_{};
    unsigned count_{},logical_{},compact_{};
public:
    constexpr unsigned count()const noexcept{return count_;}
    constexpr unsigned logical()const noexcept{return logical_;}
    constexpr unsigned compact()const noexcept{return compact_;}
    constexpr bool active()const noexcept{return count_!=0;}
    constexpr bool can_compact()const noexcept{return count_>1&&compact_<logical_;}
    constexpr void reset()noexcept{count_=logical_=compact_=0;}
    constexpr bool append(unsigned base,unsigned n,unsigned previous_logical)noexcept{
        if(count_>=spans_.size()||previous_logical!=logical_||n<3||base>65535u||n>65536u-base)return false;
        const auto next_logical=logical_+(n-2u)*3u;
        const auto next_compact=compact_+n+(count_?2u+(compact_&1u):0u);
        // A bound of 64 spans * 65536 vertices fits uint32_t.
        spans_[count_++]={base,n};logical_=next_logical;compact_=next_compact;return true;
    }
    unsigned emit_compact(std::uint16_t*out,std::size_t capacity)const noexcept{
        if(!out||!can_compact()||capacity<compact_)return 0;
        unsigned at=0;
        for(unsigned i=0;i<count_;++i){const auto s=spans_[i];at=psp::v533::append(out,at,s.base,s.vertices);}
        return at;
    }
    template<class Emit> unsigned emit_original(std::uint16_t*out,std::size_t capacity,Emit&& emit)const noexcept{
        if(!out||!active()||capacity<logical_)return 0;
        unsigned at=0;
        for(unsigned i=0;i<count_;++i){const auto s=spans_[i];const auto n=emit(out+at,s.base,s.vertices,true,false);if(n!=(s.vertices-2u)*3u)return 0;at+=n;}
        return at;
    }
};
}
