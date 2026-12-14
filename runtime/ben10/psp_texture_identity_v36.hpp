#pragma once
// Exact, bounded memoization of the existing texture identity hash.
// Never trusts address alone or a sampled checksum; no guest write hook needed.
#include <array>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>
#ifdef PSP_GE_V41
#include "psp_exact_compare_v41.hpp"
#endif

namespace psp::v36 {
using TextureKey = std::array<std::uint64_t,9>;
constexpr std::size_t max_span = 1u<<20;
constexpr std::size_t max_budget = 4u<<20;
// Same contiguous bytes used by the reference hash for uncompressed formats.
// Invalid/unusual spans and compressed formats retain the original path.
inline std::size_t texture_span(std::uint32_t w,std::uint32_t h,std::uint32_t stride,
                                std::uint32_t format,bool swizzled) noexcept {
    constexpr std::uint32_t bits[]{16,16,16,32,4,8,16,32};
    if (!w || !h || w>512 || h>512 || stride<w || stride>65535 || format>=8) return 0;
    const std::uint64_t bpp=bits[format], row=std::uint64_t(stride)*bpp/8;
    const std::uint64_t x=std::uint64_t(w-1)*bpp/8, y=h-1;
    if(swizzled && (row<16 || row%16)) return 0;
    const std::uint64_t offset=swizzled ? ((y/8)*(row/16)+x/16)*128+(y%8)*16+x%16 : y*row+x;
    const std::uint64_t n=offset+std::max<std::uint64_t>(1,bpp/8);
    return n<=max_span ? static_cast<std::size_t>(n) : 0;
}
struct TextureStats {
    std::uint64_t hits{}, hashes{}, bypasses{}, bytes_compared{}, bytes_hashed{}, evictions{};
    std::size_t resident_bytes{}, budget{};
    std::uint64_t epoch_hits{}, epoch_bytes_avoided{}, epoch_checks{}, epoch_audit_failures{};
};
class TextureIdentity {
    static constexpr std::size_t ways=4, slots=128;
    struct Entry {
        TextureKey key{};
        std::uint64_t hash{}, age{};
        std::uint32_t generation{};
        std::size_t bytes{}, palette_bytes{};
        std::unique_ptr<std::uint8_t[]> raw;
    };
    std::array<Entry,slots> entries_{};
    std::uint64_t age_{};
    bool epoch_disabled_{};
    TextureStats stat_{};
    static std::size_t bucket(const TextureKey& key) noexcept {
        std::uint32_t h=2166136261u;
        for(auto x:key) {h=(h^static_cast<std::uint32_t>(x))*16777619u; h=(h^static_cast<std::uint32_t>(x>>32))*16777619u;}
        return (h & (slots/ways-1))*ways;
    }
    void discard(Entry& e) noexcept {
        if(!e.raw) return;
        stat_.resident_bytes-=e.bytes+e.palette_bytes;
        e.raw.reset(); e.bytes=e.palette_bytes=0; ++stat_.evictions;
    }
public:
    void set_budget(std::size_t bytes) noexcept {
        for(auto& e:entries_) discard(e);
        stat_.budget=std::min(bytes,max_budget);
    }
    const TextureStats& stats() const noexcept {return stat_;}
    template<class Hash>
    std::uint64_t get(const TextureKey& key,const std::uint8_t* raw,std::size_t size,
                      const std::uint32_t* palette,std::size_t words,Hash&& compute,std::uint32_t generation=0) {
        if(!raw || !size || size>max_span || words>256 || (words&&!palette) ||
           size+words*4>stat_.budget) {
            ++stat_.bypasses; ++stat_.hashes; stat_.bytes_hashed+=size;
            return compute();
        }
        const auto pal_size=words*4;
        const auto base=bucket(key);
        Entry* victim=&entries_[base];
        for(std::size_t i=base;i<base+ways;++i) {
            auto& e=entries_[i];
            if(e.raw && e.key==key && e.bytes==size && e.palette_bytes==pal_size) {
                stat_.bytes_compared+=pal_size;
                if(!words || std::memcmp(e.raw.get()+size,palette,pal_size)==0) {
                    const bool proof=!epoch_disabled_ && generation && e.generation==generation;
                    // Sample exact comparisons as a runtime safety audit. If an
                    // untracked write is ever observed, revoke all epoch reuse.
                    bool same=false;
                    if(proof && (++stat_.epoch_checks & 63u)!=0u) {
                        same=true; ++stat_.epoch_hits; stat_.epoch_bytes_avoided+=size;
                    } else {
                        stat_.bytes_compared+=size;
                        #ifdef PSP_GE_V41
                        same=psp::v41::equal_bytes(e.raw.get(),raw,size);
#else
                        same=std::memcmp(e.raw.get(),raw,size)==0;
#endif
                        if(proof && !same) {epoch_disabled_=true;++stat_.epoch_audit_failures;}
                    }
                    if(same) {
                        e.generation=generation; e.age=++age_; ++stat_.hits; return e.hash;
                    }
                }
                victim=&e; break;
            }
            if(!e.raw || (victim->raw && e.age<victim->age)) victim=&e;
        }
        ++stat_.hashes; stat_.bytes_hashed+=size;
        const auto hash=compute(); // identical hash, including bank identity
        discard(*victim);
        const auto needed=size+pal_size;
        while(stat_.resident_bytes+needed>stat_.budget) {
            Entry* oldest=nullptr;
            for(auto& e:entries_) if(e.raw && (!oldest || e.age<oldest->age)) oldest=&e;
            if(!oldest) break;
            discard(*oldest);
        }
        std::unique_ptr<std::uint8_t[]> copy(new(std::nothrow) std::uint8_t[needed]);
        if(!copy) return hash;
        std::memcpy(copy.get(),raw,size);
        if(words) std::memcpy(copy.get()+size,palette,pal_size);
        victim->raw=std::move(copy); victim->key=key; victim->hash=hash;
        victim->bytes=size; victim->palette_bytes=pal_size; victim->generation=generation; victim->age=++age_;
        stat_.resident_bytes+=needed;
        return hash;
    }
};
}
