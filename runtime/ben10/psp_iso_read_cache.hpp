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
                      requested_bytes{}, bypass_reads{}, allocated_bytes{};
    };
    Stats stats() const noexcept { return stats_; }

    template<class Reader>
    std::size_t read(std::uint64_t image_size, std::uint64_t offset,
                     void *destination, std::size_t length, Reader reader) {
        if (!length || offset >= image_size) return 0;
        length = static_cast<std::size_t>(std::min<std::uint64_t>(length, image_size-offset));
        stats_.requested_bytes += length;
        auto disk = [&](std::uint64_t pos, void *out, std::size_t n) {
            ++stats_.disk_reads;
            const auto got = reader(pos,out,n);
            stats_.disk_bytes += got;
            return got;
        };
        // Large sequential reads already amortize SD overhead; don't pollute
        // the hot small-read cache or add a bounce-buffer copy.
        if (length >= 2 * block_size) {
            ++stats_.bypass_reads;
            return disk(offset,destination,length);
        }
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

private:
    struct Slot {
        std::unique_ptr<std::uint8_t[]> bytes;
        std::uint64_t block{}, age{};
        bool valid{};
    };
    std::array<std::array<Slot,ways>,sets> slots_{};
    std::uint64_t age_{};
    Stats stats_{};
};
}
