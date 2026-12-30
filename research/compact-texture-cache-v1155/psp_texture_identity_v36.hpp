#pragma once
#include "psp_equal_v58.hpp"
#include "psp_worker_equal_v338.hpp"
#include "psp_texture_block_codec_v1155.hpp"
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
inline bool borrow1152=false;
inline bool compress1155=false;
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
    std::uint64_t snapshot_hits{},snapshot_bytes_avoided{},snapshot_checks{},snapshot_checked_bytes{},snapshot_failures{};
    std::uint64_t immutable_inserts{},immutable_promotions{},immutable_bytes{};
    std::uint64_t compressed_inserts{},compressed_saved{},compressed_compares{},compressed_equal{};
};
class TextureIdentity {
    static constexpr std::size_t ways=4, slots=128;
    struct Entry {
        TextureKey key{};
        std::uint64_t hash{}, age{};
        std::uint32_t generation{};
        std::uint64_t snapshot_tokens[2]{};
        std::size_t bytes{}, palette_bytes{};
        std::unique_ptr<std::uint8_t[]> raw;
        const std::uint8_t* immutable{};
        std::size_t stored_raw{};bool compressed{};
        bool valid()const noexcept{return raw||immutable;}
        const std::uint8_t* raw_data()const noexcept{return immutable?immutable:raw.get();}
        const std::uint8_t* palette_data()const noexcept{return stored_raw?raw.get()+stored_raw:raw.get();}
        std::size_t owned()const noexcept{return stored_raw+palette_bytes;}
    };
    std::array<Entry,slots> entries_{};
    std::uint64_t age_{};
    bool epoch_disabled_{},snapshot_disabled_{};
    TextureStats stat_{};
    psp::v338::Comparator worker338_;
    static std::size_t bucket(const TextureKey& key) noexcept {
        std::uint32_t h=2166136261u;
        for(auto x:key) {h=(h^static_cast<std::uint32_t>(x))*16777619u; h=(h^static_cast<std::uint32_t>(x>>32))*16777619u;}
        return (h & (slots/ways-1))*ways;
    }
    void discard(Entry& e) noexcept {
        if(!e.valid()) return;
        stat_.resident_bytes-=e.owned();
        e.raw.reset();e.immutable=nullptr;e.bytes=e.palette_bytes=e.stored_raw=0;e.compressed=false;++stat_.evictions;
    }
public:
    void set_budget(std::size_t bytes) noexcept {
        for(auto& e:entries_) discard(e);
        stat_.budget=std::min(bytes,max_budget);
    }
    const TextureStats& stats() const noexcept {return stat_;}
    // Read-only exact identity query for a visual-only collector. No epoch
    // shortcut, allocation, LRU mutation or original statistics mutation.
    bool peek_exact1086(const TextureKey&key,const std::uint8_t*raw,
                        std::size_t size,const std::uint32_t*palette,
                        std::size_t words,std::uint64_t&hash)const noexcept {
        if(!raw||!size||size>max_span||words>256||(words&&!palette))return false;
        const auto base=bucket(key);const auto pal_size=words*4;
        for(std::size_t i=base;i<base+ways;++i){
            const auto&e=entries_[i];
            if(e.valid()&&e.key==key&&e.bytes==size&&e.palette_bytes==pal_size&&
               (!words||std::memcmp(e.palette_data(),palette,pal_size)==0)&&
               (e.compressed?psp::v1155::equal(e.raw.get(),e.stored_raw,raw,size):std::memcmp(e.raw_data(),raw,size)==0)){hash=e.hash;return true;}
        }
        return false;
    }

    void set_worker338(psp::v338::Mode mode)noexcept{worker338_.set(mode);}
    const psp::v338::Stats& worker338_stats()const noexcept{return worker338_.stats();}
    template<class Hash>
    std::uint64_t get(const TextureKey& key,const std::uint8_t* raw,std::size_t size,
                      const std::uint32_t* palette,std::size_t words,Hash&& compute,std::uint32_t generation=0,std::uint64_t snapshot_token=0,bool snapshot_audit=false,bool immutable_source=false) {
        // Only the caller-proven process-lifetime source pointer may be shared.
        immutable_source=immutable_source&&raw&&snapshot_token==(0x8000000000000000ull|static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(raw)));
        if(!raw || !size || size>max_span || words>256 || (words&&!palette) ||
           (!compress1155&&(immutable_source?0:size)+words*4>stat_.budget)||words*4>stat_.budget) {
            ++stat_.bypasses; ++stat_.hashes; stat_.bytes_hashed+=size;
            return compute();
        }
        const auto pal_size=words*4;
        const auto base=bucket(key);
        Entry* victim=&entries_[base];
        for(std::size_t i=base;i<base+ways;++i) {
            auto& e=entries_[i];
            if(e.valid() && e.key==key && e.bytes==size && e.palette_bytes==pal_size) {
                stat_.bytes_compared+=pal_size;
                if(!words || psp::v58::equal(e.palette_data(),palette,pal_size)) {
                    const bool proof=!epoch_disabled_ && generation && e.generation==generation;
                    // Sample exact comparisons as a runtime safety audit. If an
                    // untracked write is ever observed, revoke all epoch reuse.
                    const bool snapshot_proof=!snapshot_disabled_&&snapshot_token&&
                        (snapshot_token==e.snapshot_tokens[0]||snapshot_token==e.snapshot_tokens[1]);
                    bool same=false;
                    if(snapshot_proof&&!snapshot_audit){
                        same=true;++stat_.snapshot_hits;stat_.snapshot_bytes_avoided+=size;
                    }else if(!snapshot_proof && proof && (++stat_.epoch_checks & 63u)!=0u) {
                        same=true; ++stat_.epoch_hits; stat_.epoch_bytes_avoided+=size;
                    } else {
                        stat_.bytes_compared+=size;
                        if(e.compressed){++stat_.compressed_compares;same=psp::v1155::equal(e.raw.get(),e.stored_raw,raw,size);if(same)++stat_.compressed_equal;}
                        else same=worker338_.compare(e.raw_data(),raw,size,[&]()noexcept{
                        #if defined(PSP_GE_V41) && !defined(PSP_V71_TEXTURE_COMPARE)
                        return psp::v41::equal_bytes(e.raw_data(),raw,size);
#else
                        #ifdef PSP_V96_COMPARE_64
                return psp::v58::equal_large(e.raw_data(),raw,size);
#else
                return psp::v58::equal(e.raw_data(),raw,size);
#endif
#endif
                        });
                        if(snapshot_proof){++stat_.snapshot_checks;stat_.snapshot_checked_bytes+=size;if(!same){snapshot_disabled_=true;++stat_.snapshot_failures;}}
                        if(proof && !same) {epoch_disabled_=true;++stat_.epoch_audit_failures;}
                    }
                    if(same) {
                        // Existing full-copy entries can adopt a newly
                        // proved original immutable source without changing
                        // descriptor, hash, palette, or eviction semantics.
                        if(immutable_source&&!e.immutable){
                            std::unique_ptr<std::uint8_t[]> pal;
                            if(pal_size)pal.reset(new(std::nothrow)std::uint8_t[pal_size]);
                            if(!pal_size||pal){if(pal_size)std::memcpy(pal.get(),palette,pal_size);e.raw=std::move(pal);e.immutable=raw;stat_.resident_bytes-=e.stored_raw;e.stored_raw=0;e.compressed=false;++stat_.immutable_promotions;stat_.immutable_bytes+=size;}
                        }
                        if(snapshot_token!=0&&snapshot_token!=e.snapshot_tokens[0]){
                            e.snapshot_tokens[1]=e.snapshot_tokens[0];e.snapshot_tokens[0]=snapshot_token;
                        }
                        e.generation=generation; e.age=++age_; ++stat_.hits; return e.hash;
                    }
                }
                victim=&e; break;
            }
            if(!e.valid() || (victim->valid() && e.age<victim->age)) victim=&e;
        }
        ++stat_.hashes; stat_.bytes_hashed+=size;
        const auto hash=compute(); // identical hash, including bank identity
        std::size_t stored_raw=immutable_source?0:size;bool compressed=false;
        if(compress1155&&!immutable_source&&size>=4096){
            const auto encoded=psp::v1155::measure(raw,size);
            if(encoded<=size-size/5u){stored_raw=encoded;compressed=true;}
        }
        const auto needed=stored_raw+pal_size;
        if(needed>stat_.budget)return hash;
        discard(*victim);
        while(stat_.resident_bytes+needed>stat_.budget) {
            Entry* oldest=nullptr;
            for(auto& e:entries_) if(e.valid() && (!oldest || e.age<oldest->age)) oldest=&e;
            if(!oldest) break;
            discard(*oldest);
        }
        std::unique_ptr<std::uint8_t[]> copy;
        if(needed)copy.reset(new(std::nothrow) std::uint8_t[needed]);
        if(needed&&!copy)return hash;
        if(compressed){if(!psp::v1155::encode(raw,size,copy.get(),stored_raw))return hash;}
        else if(!immutable_source)std::memcpy(copy.get(),raw,size);
        if(words)std::memcpy(copy.get()+stored_raw,palette,pal_size);
        victim->raw=std::move(copy);victim->immutable=immutable_source?raw:nullptr;victim->stored_raw=stored_raw;victim->compressed=compressed;victim->key=key;victim->hash=hash;
        if(immutable_source){++stat_.immutable_inserts;stat_.immutable_bytes+=size;}
        if(compressed){++stat_.compressed_inserts;stat_.compressed_saved+=size-stored_raw;}
        victim->bytes=size; victim->palette_bytes=pal_size; victim->generation=generation; victim->age=++age_;
        victim->snapshot_tokens[0]=snapshot_token;victim->snapshot_tokens[1]=0;
        stat_.resident_bytes+=needed;
        return hash;
    }
};
}
