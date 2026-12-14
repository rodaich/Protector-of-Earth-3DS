#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>
namespace psp::v40 {
// Direct-mapped, full descriptor equality. Never owns map nodes.
template<class Entry,std::size_t Slots=32>
class TextureFront {
    static_assert(Slots && !(Slots&(Slots-1)));
    using Key=std::array<std::uint64_t,9>;
    struct Slot {Key key{};Entry* entry{};};
    std::array<Slot,Slots> slots_{};
    static std::size_t slot(const Key& k) noexcept {
        auto a=static_cast<std::uint32_t>(k[0]);
        return ((a>>4)^(a>>11)^(a>>19)^static_cast<std::uint32_t>(k[4]+k[5]+k[1]+k[8]))&(Slots-1);
    }
public:
    Entry* find(const Key& k) noexcept {
        auto& s=slots_[slot(k)];
        return s.entry && s.key==k?s.entry:nullptr;
    }
    void remember(const Key& k,Entry* e) noexcept {slots_[slot(k)]={k,e};}
    void clear() noexcept {for(auto& s:slots_)s.entry=nullptr;}
};
// Compare state without constructing a temporary signature on a batch join.
// Full original signature including bitwise float matrices; no heuristic hash.
template<class Emit>
bool signature_matches(const std::vector<std::uint32_t>& old,std::size_t words,Emit&& emit) {
    if(old.size()!=words)return false;
    std::size_t at=0;
    auto part=[&](const void* data,std::size_t n){
        if(n>words-at || std::memcmp(old.data()+at,data,n*sizeof(std::uint32_t))!=0)return false;
        at+=n;return true;
    };
    return emit(part)&&at==words;
}
template<class Emit>
void signature_build(std::vector<std::uint32_t>& dst,std::size_t words,Emit&& emit) {
    dst.resize(words);std::size_t at=0;
    auto part=[&](const void* data,std::size_t n){
        std::memcpy(dst.data()+at,data,n*sizeof(std::uint32_t));at+=n;return true;
    };
    emit(part);
}
}
