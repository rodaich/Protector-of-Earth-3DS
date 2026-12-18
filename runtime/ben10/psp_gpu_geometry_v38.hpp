#pragma once
// Complement the V35 small-block pool using only its previously unused tail.
// Exact source equality and per-submission pinning; no added linear memory.
#include "psp_gpu_geometry_v35.hpp"
namespace psp::v38 {
#ifdef PSP_GE_V47
constexpr std::uint32_t max_vertices=256, max_raw=8192;
#else
constexpr std::uint32_t max_vertices=32, max_raw=2048;
#endif
struct Stats {
    std::uint64_t candidates{}, hits{}, misses{}, blocked{}, bypasses{}, bytes_reused{}, bytes_written{};
    std::uint64_t too_large{}, raw_missing{};
};
class LargeGeometry {
    static constexpr std::uint32_t model_stride=36,skin_stride=68,model_n=32,skin_n=16,model_slots=64,skin_slots=8;
    static constexpr auto model_start=v35::align_up(v35::ResidentGeometry::used_end(),model_stride);
    static constexpr auto skin_start=v35::align_up(model_start+model_n*model_stride*model_slots,skin_stride);
    static_assert(model_start>=v35::ResidentGeometry::used_end());
    static_assert(skin_start+skin_n*skin_stride*skin_slots<=v35::expanded_bytes);
    template<unsigned Raw> struct Entry {
        v35::Key key{};
        std::uint64_t epoch{};
        bool valid{};
        std::array<std::uint8_t,Raw> raw{};
    };
    std::array<Entry<2048>,model_slots> model_{};
    std::array<Entry<2048>,skin_slots> skin_{};
#ifdef PSP_GE_V47
    static constexpr auto start128=v35::align_up(skin_start+skin_n*skin_stride*skin_slots,model_stride);
#ifdef PSP_GE_V52
    static constexpr auto start256=start128+64*128*model_stride;
#else
    static constexpr auto start256=start128+32*128*model_stride;
#endif
#ifdef PSP_GE_V52
    static constexpr auto start80=v35::align_up(start256+16*256*model_stride,skin_stride);
#else
    static constexpr auto start80=v35::align_up(start256+8*256*model_stride,skin_stride);
#endif
#ifdef PSP_GE_V52
    static_assert(start80+32*80*skin_stride<=v35::expanded_bytes);
#else
    static_assert(start80+16*80*skin_stride<=v35::expanded_bytes);
#endif
#ifdef PSP_GE_V52
    std::array<Entry<4096>,64> model128_{};
#else
    std::array<Entry<4096>,32> model128_{};
#endif
#ifdef PSP_GE_V52
    std::array<Entry<8192>,16> model256_{};
#else
    std::array<Entry<8192>,8> model256_{};
#endif
#ifdef PSP_GE_V52
    std::array<Entry<4096>,32> skin80_{};
#else
    std::array<Entry<4096>,16> skin80_{};
#endif
#endif
    std::uint64_t epoch_{};
    std::uint32_t dirty_lo_{v35::invalid},dirty_hi_{};
    Stats stats_{};
    static std::uint32_t hash(const v35::Key& k) {
        auto h=k.address^(k.vtype*0x9e3779b9u)^(k.count*0x85ebca6bu)^k.material;
        h^=h>>16;h*=0x7feb352du;h^=h>>15;return h;
    }
    template<std::size_t N,std::uint32_t ways,unsigned Raw,class Decode>
    std::uint32_t find(std::array<Entry<Raw>,N>& table,std::uint32_t start,std::uint32_t stride,std::uint32_t capacity,
        const v35::Key& k,const std::uint8_t* raw,std::uint8_t* arena,Decode&& decode) {
#ifdef PSP_GE_V48
        constexpr auto width=ways*2;
#else
        constexpr auto width=ways;
#endif
        const auto begin=(hash(k)&(N/width-1))*width;
        std::uint32_t victim=v35::invalid;
        for(std::uint32_t i=begin;i<begin+width;++i) {
            auto& e=table[i];
            if(e.valid&&e.key==k&&std::memcmp(e.raw.data(),raw,k.size)==0) {
                e.epoch=epoch_;++stats_.hits;stats_.bytes_reused+=std::uint64_t(k.count)*stride;
                return start+i*capacity*stride;
            }
            if(!e.valid || e.epoch!=epoch_) {
                if(victim==v35::invalid||!e.valid||(table[victim].valid&&e.epoch<table[victim].epoch))victim=i;
            }
        }
        ++stats_.misses;
        if(victim==v35::invalid){++stats_.blocked;return v35::invalid;}
        auto& e=table[victim];
        const auto at=start+victim*capacity*stride;
        decode(arena+at);
        std::memcpy(e.raw.data(),raw,k.size);e.key=k;e.epoch=epoch_;e.valid=true;
        dirty_lo_=std::min(dirty_lo_,at);dirty_hi_=std::max(dirty_hi_,at+k.count*stride);
        stats_.bytes_written+=std::uint64_t(k.count)*stride;
        return at;
    }
public:
    void begin_submission(){++epoch_;}
    template<class Decode>
    std::uint32_t get(const v35::Key& k,const std::uint8_t* raw,std::uint8_t* arena,std::uint32_t stride,Decode&& decode){
        ++stats_.candidates;
        if(k.count<=v35::max_vertices || !k.size || !epoch_) {++stats_.bypasses;return v35::invalid;}
#ifdef PSP_GE_V47
        if(raw && stride==model_stride && k.count>model_n){
            if(k.count<=128 && k.size<=4096)
#ifdef PSP_GE_V52
                return find<64,4>(model128_,start128,stride,128,k,raw,arena,decode);
#else
                return find<32,4>(model128_,start128,stride,128,k,raw,arena,decode);
#endif
            if(k.count<=256 && k.size<=8192)
#ifdef PSP_GE_V52
                return find<16,4>(model256_,start256,stride,256,k,raw,arena,decode);
#else
                return find<8,4>(model256_,start256,stride,256,k,raw,arena,decode);
#endif
        }
        if(raw && stride==skin_stride && k.count>skin_n && k.count<=80 && k.size<=4096)
#ifdef PSP_GE_V52
            return find<32,4>(skin80_,start80,stride,80,k,raw,arena,decode);
#else
            return find<16,4>(skin80_,start80,stride,80,k,raw,arena,decode);
#endif
#endif
        if(k.size>2048 || (stride==model_stride&&k.count>model_n) ||
           (stride==skin_stride&&k.count>skin_n) || (stride!=model_stride&&stride!=skin_stride)){
            ++stats_.too_large;++stats_.bypasses;return v35::invalid;
        }
        if(!raw){++stats_.raw_missing;++stats_.bypasses;return v35::invalid;}
        if(stride==model_stride)return find<model_slots,4>(model_,model_start,stride,model_n,k,raw,arena,decode);
        return find<skin_slots,2>(skin_,skin_start,stride,skin_n,k,raw,arena,decode);
    }
    template<class Flush>void flush_dirty(Flush&& flush){
        if(dirty_lo_!=v35::invalid)flush(dirty_lo_,dirty_hi_-dirty_lo_);
        dirty_lo_=v35::invalid;dirty_hi_=0;
    }
    const Stats& stats()const noexcept{return stats_;}
};
}
