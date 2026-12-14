#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace psp::v40 {
// Full-PC equality; positive entries only. Registration revokes the table,
// including aliases and import overrides. Do not bypass the interpreter.
template<class Function,std::size_t Slots=256>
class DispatchCache {
    static_assert(Slots && !(Slots&(Slots-1)));
    struct Entry {std::uint32_t pc{};Function function{};};
    std::array<Entry,Slots> entries_{};
    bool populated_{};
    std::uint32_t hits_{},misses_{};
public:
    template<class Resolve>
    Function get(std::uint32_t pc,Resolve&& resolve) noexcept {
        auto& e=entries_[((pc>>2)^(pc>>11)^(pc>>20))&(Slots-1)];
        if(e.function && e.pc==pc){++hits_;return e.function;}
        ++misses_;
        auto f=resolve(pc);
        if(f){e={pc,f};populated_=true;}
        return f;
    }
    void invalidate() noexcept {
        if(!populated_)return;
        for(auto& e:entries_)e.function=nullptr;
        populated_=false;
    }
    std::uint32_t hits()const noexcept{return hits_;}
    std::uint32_t misses()const noexcept{return misses_;}
};
}
