#pragma once
// Bounded, exact, CPU-independent GPU vertex storage. No guest assets are
// embedded. An entry may only be overwritten after a submission fence.
#include <array>
#include <cstdint>
#include <cstring>
#include <algorithm>

namespace psp::v35 {
constexpr std::uint32_t invalid = ~0u;
constexpr std::uint32_t expanded_bytes = (1792u << 10) - 128u;
#ifdef PSP_GE_V52
constexpr std::uint32_t transient_bytes = 960u << 10;
#else
constexpr std::uint32_t transient_bytes = 1280u << 10;
#endif
constexpr std::uint32_t max_vertices = 8;
constexpr std::uint32_t max_raw = 512;
constexpr std::uint32_t align_up(std::uint32_t n, std::uint32_t a) { return (n+a-1u)/a*a; }
struct Key {
    std::uint32_t address{}, vtype{}, count{}, material{}, size{};
    bool operator==(const Key &r) const noexcept {
        return address==r.address && vtype==r.vtype && count==r.count && material==r.material && size==r.size;
    }
};
struct Counters {
    std::uint64_t hits{}, misses{}, blocked{}, bypasses{}, bytes_reused{}, writes{};
};
class ResidentGeometry {
    static constexpr std::uint32_t model_stride=36, skin_stride=68;
#ifdef PSP_GE_V47
    static constexpr std::uint32_t model_slots=256, skin_slots=64;
#else
    static constexpr std::uint32_t model_slots=1024, skin_slots=256;
#endif
    static constexpr std::uint32_t model_start=align_up(transient_bytes,model_stride);
    static constexpr std::uint32_t skin_start=align_up(model_start+model_stride*max_vertices*model_slots,skin_stride);
    static_assert(skin_start+skin_stride*max_vertices*skin_slots <= expanded_bytes,
                  "vertex pool must fit in the linear arena");
    static_assert(expanded_bytes/28u < 65536u, "16-bit index limit");
    struct Slot {
        Key key{};
        std::uint64_t epoch{};
        bool valid{};
        std::array<std::uint8_t,max_raw> source{};
    };
    std::array<Slot,model_slots> model_{};
    std::array<Slot,skin_slots> skin_{};
    std::uint64_t epoch_{};
    std::uint32_t dirty_start_{invalid}, dirty_end_{};
    Counters stats_{};
    static std::uint32_t hash(const Key &k) noexcept {
        std::uint32_t h=k.address ^ (k.vtype*0x9e3779b9u) ^ (k.count*0x85ebca6bu) ^ k.material;
        h ^= h>>16; h *= 0x7feb352du; h ^= h>>15;
        return h;
    }
    template<class Decode, std::size_t N>
    std::uint32_t get_impl(std::array<Slot,N>& slots, std::uint32_t start, std::uint32_t stride,
        const Key& key,const std::uint8_t* raw,std::uint8_t* arena,Decode&& decode) {
#ifdef PSP_GE_V48
        constexpr unsigned ways=8;
#else
        constexpr unsigned ways=2;
#endif
        const auto base=(hash(key)&(N/ways-1u))*ways;
        std::uint32_t victim=invalid;
        for(std::uint32_t i=base;i<base+ways;++i) {
            auto& s=slots[i];
            if(s.valid && s.key==key && std::memcmp(s.source.data(),raw,key.size)==0) {
                s.epoch=epoch_;
                ++stats_.hits; stats_.bytes_reused+=key.count*stride;
                return start+i*max_vertices*stride;
            }
            // A slot from the open submission may still be referenced by
            // pending draws. Never overwrite it, even for a matching key.
            if(!s.valid || s.epoch!=epoch_) {
                if(victim==invalid || !s.valid || (slots[victim].valid && s.epoch<slots[victim].epoch)) victim=i;
            }
        }
        ++stats_.misses;
        if(victim==invalid) { ++stats_.blocked; return invalid; }
        auto& s=slots[victim];
        const std::uint32_t at=start+victim*max_vertices*stride;
        decode(arena+at);
        std::memcpy(s.source.data(),raw,key.size);
        s.key=key; s.valid=true; s.epoch=epoch_;
        dirty_start_=std::min(dirty_start_,at);
        dirty_end_=std::max(dirty_end_,at+key.count*stride);
        stats_.writes+=key.count*stride;
        return at;
    }
public:
    static constexpr std::uint32_t used_end() noexcept { return skin_start+skin_stride*max_vertices*skin_slots; }
    // Called only after the GPU fence at C3D_FrameBegin.
    void begin_submission() noexcept { ++epoch_; }
    template<class Decode>
    std::uint32_t get(const Key& key,const std::uint8_t* raw,std::uint8_t* arena,std::uint32_t stride,Decode&& decode) {
        if(!epoch_ || !raw || !key.size || key.size>max_raw || !key.count || key.count>max_vertices) {
            ++stats_.bypasses; return invalid;
        }
        if(stride==model_stride) return get_impl(model_,model_start,stride,key,raw,arena,decode);
        if(stride==skin_stride) return get_impl(skin_,skin_start,stride,key,raw,arena,decode);
        ++stats_.bypasses; return invalid;
    }
    template<class Flush> void flush_dirty(Flush&& flush) {
        if(dirty_start_!=invalid) flush(dirty_start_,dirty_end_-dirty_start_);
        dirty_start_=invalid; dirty_end_=0;
    }
    const Counters& stats() const noexcept { return stats_; }
};
}
