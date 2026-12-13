#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>

namespace ben10::v26 {
// Native-side decoded texture working set. Only a synchronous draw whose
// source is disjoint from BOTH render targets may use this cache. Exact
// source/palette comparison at each draw allows reuse across lists/frames.
using Rgba=std::array<std::uint8_t,4>;
struct Layout {
    std::uint32_t width{},height{},row_bytes{},format{},bits{};
    bool swizzled{};
    bool operator==(const Layout &o) const noexcept {
        return width==o.width&&height==o.height&&row_bytes==o.row_bytes&&
            format==o.format&&bits==o.bits&&swizzled==o.swizzled;
    }
};
struct Stats {
    std::uint64_t draws{},reused_draws{},decoded{},hits{},rejected{},snapshot_bytes{};
};
class TextureCache {
public:
    static constexpr std::size_t source_limit=64u*1024u;
    static constexpr std::size_t slots=4096;
    struct Entry {
        Layout layout{};
        std::unique_ptr<std::uint8_t[]> bytes;
        std::size_t size{};
        std::array<Rgba,256> palette{};
        std::array<std::uint32_t,slots> tags{};
        std::array<Rgba,slots> colors{};
        std::uint64_t age{};
        bool valid{};
#ifdef PSP_GE_V29
        std::unique_ptr<Rgba[]> dense_colors;
        std::array<std::uint32_t,512> dense_valid{};
        bool dense_active{};
#endif
    };
#ifdef PSP_GE_V29
    // 16K RGBA texels + bitmap per entry, lazily allocated; max ~132 KiB
    // across two entries. Exact snapshots still gate every cross-draw hit.
    static constexpr unsigned dense_limit=16384;
    bool dense_enabled=true;
    std::uint64_t dense_hits{},dense_misses{},dense_entries{};
#endif
    bool enabled=true;
    Stats stats{};
    Entry *prepare(const std::uint8_t *p,std::size_t n,Layout l,const std::array<Rgba,256>& palette) {
        if(!enabled || !p || !n || n>source_limit || !l.width || !l.height ||
           l.width>1024u || l.height>1024u) {++stats.rejected;return nullptr;}
        ++stats.draws;
        for(auto &e:entries_) {
            if(e && e->valid && e->layout==l && e->size==n &&
               (l.format<4u || e->palette==palette) && std::memcmp(e->bytes.get(),p,n)==0) {
                ++stats.reused_draws;e->age=++clock_;return e.get();
            }
        }
        auto *slot=&entries_[0];
        for(auto &e:entries_) if(!e || (*slot && e->age<(*slot)->age))slot=&e;
        if(!*slot)slot->reset(new(std::nothrow) Entry);
        if(!*slot){++stats.rejected;return nullptr;}
        auto &e=**slot;
        if(!e.bytes)e.bytes.reset(new(std::nothrow) std::uint8_t[source_limit]);
        if(!e.bytes){++stats.rejected;return nullptr;}
        std::memcpy(e.bytes.get(),p,n);stats.snapshot_bytes+=n;
        e.layout=l;e.size=n;e.palette=palette;e.tags.fill(0);
#ifdef PSP_GE_V29
        const auto pixels=static_cast<std::uint64_t>(l.width)*l.height;
        e.dense_active=false;
        if(dense_enabled && pixels<=dense_limit) {
            if(!e.dense_colors)e.dense_colors.reset(new(std::nothrow) Rgba[dense_limit]);
            if(e.dense_colors) {
                e.dense_valid.fill(0);e.dense_active=true;++dense_entries;
            }
        }
#endif
        e.valid=true;e.age=++clock_;return &e;
    }
    template<class Fetch> Rgba sample(Entry &e,unsigned x,unsigned y,Fetch fetch) {
        if(x>=e.layout.width||y>=e.layout.height)return fetch();
#ifdef PSP_GE_V29
        if(dense_enabled && e.dense_active) {
            const unsigned i=y*e.layout.width+x, word=i>>5u;
            const std::uint32_t bit=1u<<(i&31u);
            if(e.dense_valid[word]&bit){++stats.hits;++dense_hits;return e.dense_colors[i];}
            const Rgba value=fetch();
            e.dense_colors[i]=value;e.dense_valid[word]|=bit;
            ++stats.decoded;++dense_misses;
            return value;
        }
#endif
        const auto tag=1u+x+(y<<10u);
        // Adjacent texels and rows occupy different sets. Full tag equality
        // prevents aliases. No eagerly decoded texels outside visible geometry.
        const auto slot=(x+y*131u)&(slots-1u);
        if(e.tags[slot]==tag){++stats.hits;return e.colors[slot];}
        ++stats.decoded;e.tags[slot]=tag;return e.colors[slot]=fetch();
    }
private:
    std::array<std::unique_ptr<Entry>,2> entries_{};
    std::uint64_t clock_{};
};
// Synchronous renderer only; never enabled for concurrent GE worker.
inline TextureCache textures;
}
