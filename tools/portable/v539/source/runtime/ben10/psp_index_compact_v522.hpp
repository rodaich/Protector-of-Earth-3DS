#pragma once
#include <cstdint>
namespace psp::v522 {
// Keep original logical capacity checks and batch boundaries. Only the real
// index cursor omits reservations for native DrawArrays (no indices read).
struct Cursor {
    std::uint32_t physical{};
    constexpr void reset() noexcept {physical=0;}
    static constexpr std::uint32_t bytes(std::uint32_t count) noexcept{return (count*2u+3u)&~3u;}
    constexpr void commit(std::uint32_t count,bool direct,bool compact) noexcept {
        if(!direct||!compact)physical+=bytes(count);
    }
};
struct Stats {
    std::uint64_t frame_count{},logical_bytes{},physical_bytes{},skipped_bytes{},flush_calls{},array_reservations{},capacity_flushes{},batch_capacity_flushes{};
};
}
