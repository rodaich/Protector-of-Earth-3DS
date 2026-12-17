#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace psp::v40 {
// Full-PC equality; positive entries only. Registration revokes the table,
// including aliases and import overrides. Do not bypass the interpreter.
template<class Function,std::size_t Slots=
#ifdef PSP_GE_V45
512
#else
256
#endif
>
class DispatchCache {
    static_assert(Slots && !(Slots&(Slots-1)));
    struct Entry {std::uint32_t pc{};Function function{};};
#ifdef PSP_GE_V45
    struct Set { Entry first{},second{}; bool replace_first{}; };
    std::array<Set,Slots> entries_{};
#else
    std::array<Entry,Slots> entries_{};
#endif
    bool populated_{};
    std::uint32_t hits_{},misses_{};
public:
    template<class Resolve>
    Function get(std::uint32_t pc,Resolve&& resolve) noexcept {
#ifdef PSP_GE_V45
        auto& set=entries_[((pc>>2)^(pc>>11)^(pc>>20))&(Slots-1)];
        if(set.first.function && set.first.pc==pc){++hits_;set.replace_first=false;return set.first.function;}
        if(set.second.function && set.second.pc==pc){++hits_;set.replace_first=true;return set.second.function;}
        ++misses_;
        auto f=resolve(pc);
        if(f) {
            if(!set.first.function || (set.second.function && set.replace_first)) {
                set.first={pc,f};set.replace_first=false;
            } else {set.second={pc,f};set.replace_first=true;}
            populated_=true;
        }
        return f;
#else
        auto& e=entries_[((pc>>2)^(pc>>11)^(pc>>20))&(Slots-1)];
        if(e.function && e.pc==pc){++hits_;return e.function;}
        ++misses_;
        auto f=resolve(pc);
        if(f){e={pc,f};populated_=true;}
        return f;
#endif
    }
    void invalidate() noexcept {
        if(!populated_)return;
#ifdef PSP_GE_V45
        for(auto& e:entries_)e=Set{};
#else
        for(auto& e:entries_)e.function=nullptr;
#endif
        populated_=false;
    }
    std::uint32_t hits()const noexcept{return hits_;}
    std::uint32_t misses()const noexcept{return misses_;}
};
}
