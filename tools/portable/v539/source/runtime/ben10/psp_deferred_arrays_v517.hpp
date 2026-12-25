#pragma once
#include <cstdint>
namespace psp::v517 {
// A batch may contain only one contiguous original non-indexed primitive.
// Defer expanding it until another primitive joins. Keep the logical index
// reservation identical to V53; no change to batch boundaries or ordering.
enum class Topology:unsigned {List=0,Strip=1,Fan=2};
struct Deferred {
    unsigned first{},vertices{},indices{};
    Topology topology{Topology::List};
    constexpr bool active()const noexcept{return indices!=0;}
    static constexpr unsigned index_count(unsigned n,Topology t) noexcept {
        if(n<3)return 0;
        return t==Topology::List?n-n%3:(n-2)*3;
    }
    constexpr bool try_first(unsigned mode,unsigned logical,unsigned base,unsigned n,Topology t) noexcept {
        if(!mode||logical||active()||n<3||base>65535u||n>65536u-base)return false;
        if(t!=Topology::List&&mode<2)return false;
        first=base; topology=t; indices=index_count(n,t);
        vertices=t==Topology::List?indices:n;
        return active();
    }
    constexpr void reset() noexcept{*this=Deferred{};}
    template<class Emit> unsigned materialize(std::uint16_t* dest,Emit&& emit) {
        if(!active())return 0;
        const auto got=emit(dest,first,vertices,topology==Topology::Strip,topology==Topology::Fan);
        reset();return got;
    }
};
struct Stats {std::uint64_t arrays{},indices_avoided{},vertices{},deferred{},materialized{},materialize_failures{},list{},strip{},fan{};};
}
