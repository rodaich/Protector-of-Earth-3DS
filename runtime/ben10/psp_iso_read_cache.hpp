#pragma once
// Read-only, bounded shared ISO cache. Caller serializes access with the
// existing ISO stream mutex. Cache entries are never shared across images.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <new>

namespace p3p3ds::vfs {
class IsoReadCache {
public:
    static constexpr std::size_t block_size = 32u * 1024u;
#ifdef PSP_ISO_CACHE_SETS
    static constexpr std::size_t sets = PSP_ISO_CACHE_SETS;
#else
    static constexpr std::size_t sets = 32;
#endif
    static_assert(sets==32 || sets==64 || sets==128 || sets==256);
    static constexpr std::size_t ways = 2;
    static constexpr std::size_t max_bytes = block_size * sets * ways;
    struct Stats {
        std::uint64_t hits{}, misses{}, disk_reads{}, disk_bytes{},
                      requested_bytes{}, bypass_reads{}, allocated_bytes{},
                      planned_requests{}, planned_bytes{}, planned_seed_blocks{}, v26_large_hits{},v26_large_bytes{};
    };
#ifdef PSP_GE_V26
    inline static bool reuse_large_reads=true;
#endif
    Stats stats() const noexcept { return stats_; }
#ifdef PSP_ISO_PLAN_V6
    static constexpr std::size_t max_plan = 16;
    struct TraceEntry { std::uint64_t block{}; std::uint16_t count{}; };
    void configure_plan(const std::uint64_t *blocks, std::size_t count) {
        plan_count_=std::min(count,max_plan);
        for(std::size_t i=0;i<plan_count_;++i) plan_[i]=blocks[i];
        std::sort(plan_.begin(),plan_.begin()+plan_count_);
        plan_count_=static_cast<std::size_t>(std::unique(plan_.begin(),plan_.begin()+plan_count_)-plan_.begin());
        plan_enabled_=true;
    }
    const auto &trace() const noexcept { return trace_; }
    std::size_t plan_count() const noexcept { return plan_count_; }
#endif

    template<class Reader>
    std::size_t read(std::uint64_t image_size, std::uint64_t offset,
                     void *destination, std::size_t length, Reader reader) {
        if (!length || offset >= image_size) return 0;
        length = static_cast<std::size_t>(std::min<std::uint64_t>(length, image_size-offset));
        stats_.requested_bytes += length;
#ifdef PSP_GE_V26
        // A hot streaming request can be served as one logical read without
        // touching SD. Never split a cold large read into extra disk seeks.
        if(reuse_large_reads && length>=2*block_size && length<=16*block_size) {
            const auto first=offset/block_size,last=(offset+length-1)/block_size;
            bool all=true;
            for(auto block=first;block<=last;++block) {
                bool found=false;
                for(auto &slot:slots_[block%sets]) if(slot.valid&&slot.block==block) {found=true;break;}
                if(!found){all=false;break;}
            }
            if(all) {
                auto *out=static_cast<std::uint8_t*>(destination);
                std::size_t done=0;
                while(done<length) {
                    const auto pos=offset+done,block=pos/block_size;
                    const auto from=static_cast<std::size_t>(pos%block_size);
                    const auto n=std::min(length-done,block_size-from);
                    for(auto &slot:slots_[block%sets]) if(slot.valid&&slot.block==block) {
                        std::memcpy(out+done,slot.bytes.get()+from,n);
                        slot.age=++age_;++stats_.hits;break;
                    }
                    done+=n;
                }
                ++stats_.v26_large_hits;stats_.v26_large_bytes+=length;
                return length;
            }
        }
#endif
        auto disk = [&](std::uint64_t pos, void *out, std::size_t n) {
            ++stats_.disk_reads;
            const auto got = reader(pos,out,n);
            stats_.disk_bytes += got;
            return got;
        };
#ifdef PSP_ISO_PLAN_V6
        if(plan_enabled_) {
            // Bounded heavy-hitter telemetry, buffered in RAM; no SD logging in read().
            const auto first=offset/block_size;
            const auto last=(offset+length-1)/block_size;
            for(auto block=first;block<=last && block-first<64u;++block) {
                auto &e=trace_[block%trace_.size()];
                if(!e.count || e.block==block) {
                    e.block=block; if(e.count<65535u) ++e.count;
                } else if(--e.count==0) { e.block=block; e.count=1; }
            }
            // Reuse only the planned blocks already resident in RAM. A cold
            // large read stays contiguous, then seeds complete planned blocks
            // directly from the caller's buffer (no extra disk I/O).
            if(length>=2*block_size) {
                auto *out=static_cast<std::uint8_t *>(destination);
                std::size_t done=0;
                while(done<length) {
                    const auto pos=offset+done;
                    const auto block=pos/block_size;
                    auto it=std::lower_bound(plan_.begin(),plan_.begin()+plan_count_,block);
                    while(it!=plan_.begin()+plan_count_ && !resident(*it)) ++it;
                    if(it!=plan_.begin()+plan_count_ && *it==block) {
                        const auto n=std::min(length-done,block_size-static_cast<std::size_t>(pos%block_size));
                        ++stats_.planned_requests;
                        const auto got=read_cached(image_size,pos,out+done,n,disk);
                        stats_.planned_bytes+=got;
                        done+=got;
                        if(got!=n) return done;
                    } else {
                        auto n=length-done;
                        if(it!=plan_.begin()+plan_count_ && *it<=UINT64_MAX/block_size) {
                            const auto next=*it*block_size;
                            if(next>pos) n=static_cast<std::size_t>(std::min<std::uint64_t>(n,next-pos));
                        }
                        ++stats_.bypass_reads;
                        const auto got=disk(pos,out+done,n);
                        seed_blocks(image_size,pos,out+done,got);
                        done+=got;
                        if(got!=n) return done;
                    }
                }
                return done;
            }
        }
#endif
        // Reference profiles preserve the original bypass policy.
        if (length >= 2 * block_size) {
            ++stats_.bypass_reads;
            return disk(offset,destination,length);
        }
        return read_cached(image_size,offset,destination,length,disk);
    }

private:
    template<class Reader>
    std::size_t read_cached(std::uint64_t image_size, std::uint64_t offset,
                     void *destination, std::size_t length, Reader disk) {
        auto *out = static_cast<std::uint8_t *>(destination);
        std::size_t done = 0;
        while (done < length) {
            const auto pos = offset + done;
            const auto block = pos / block_size;
            const auto from = static_cast<std::size_t>(pos % block_size);
            const auto base = block * block_size;
            const auto valid = static_cast<std::size_t>(
                std::min<std::uint64_t>(block_size,image_size-base));
            const auto take = std::min(length-done,valid-from);
            auto &set = slots_[block % sets];
            Slot *slot = nullptr;
            for (auto &s : set) {
                if (s.valid && s.block == block) { slot = &s; break; }
            }
            if (slot) {
                ++stats_.hits;
            } else {
                ++stats_.misses;
                slot = &set[0];
                for (auto &s : set)
                    if (!s.valid || (slot->valid && s.age < slot->age)) slot = &s;
                if (!slot->bytes) {
                    slot->bytes.reset(new (std::nothrow) std::uint8_t[block_size]);
                    if (slot->bytes) stats_.allocated_bytes += block_size;
                }
                // Allocation or prefetch failure must not change guest read
                // semantics. Invalidate the victim and retry the exact span.
                slot->valid = false;
                if (!slot->bytes || disk(base,slot->bytes.get(),valid) != valid) {
                    ++stats_.bypass_reads;
                    const auto got = disk(pos,out+done,take);
                    done += got;
                    if (got != take) return done;
                    continue;
                }
                slot->block = block;
                slot->valid = true;
            }
            slot->age = ++age_;
            std::memcpy(out+done,slot->bytes.get()+from,take);
            done += take;
        }
        return done;
    }

#ifdef PSP_ISO_PLAN_V6
    std::array<std::uint64_t,max_plan> plan_{};
    std::array<TraceEntry,512> trace_{};
    std::size_t plan_count_{};
    bool plan_enabled_{};
#endif
    struct Slot {
        std::unique_ptr<std::uint8_t[]> bytes;
        std::uint64_t block{}, age{};
        bool valid{};
    };
#ifdef PSP_ISO_PLAN_V6
    bool resident(std::uint64_t block) const {
        for(const auto &s:slots_[block%sets]) if(s.valid && s.block==block) return true;
        return false;
    }
    void seed_blocks(std::uint64_t image_size,std::uint64_t pos,const std::uint8_t *data,std::size_t got) {
        if(!got) return;
#ifdef PSP_CACHE_V11
        const auto first=pos/block_size+(pos%block_size!=0);
        const auto limit=std::min<std::size_t>(16,got/block_size+1);
        for(std::size_t i=0;i<plan_count_+limit;++i) {
            const auto block=i<plan_count_?plan_[i]:first+i-plan_count_;
#else
        for(std::size_t i=0;i<plan_count_;++i) {
            const auto block=plan_[i];
#endif
            if(block>UINT64_MAX/block_size) continue;
            const auto base=block*block_size;
            if(base<pos || base>=image_size || base-pos>=got || resident(block)) continue;
            const auto valid=static_cast<std::size_t>(std::min<std::uint64_t>(block_size,image_size-base));
            if(valid>got-(base-pos)) continue;
            auto &set=slots_[block%sets];
            auto *slot=&set[0];
            for(auto &s:set) if(!s.valid || (slot->valid && s.age<slot->age)) slot=&s;
            if(!slot->bytes) {
                slot->bytes.reset(new(std::nothrow) std::uint8_t[block_size]);
                if(slot->bytes) stats_.allocated_bytes+=block_size;
            }
            if(!slot->bytes) continue;
            std::memcpy(slot->bytes.get(),data+(base-pos),valid);
            slot->block=block; slot->age=++age_; slot->valid=true;
            ++stats_.planned_seed_blocks;
        }
    }
#endif
    std::array<std::array<Slot,ways>,sets> slots_{};
    std::uint64_t age_{};
    Stats stats_{};
};
}
