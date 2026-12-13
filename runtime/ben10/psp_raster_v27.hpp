#pragma once
#include <cstdint>
namespace ben10::v27 {
// Runtime switch for exact raster comparison; set once before guest execution.
// No concurrent mutation. The old path remains available for A/B.
inline bool fast_fragments=true;
constexpr bool depth_required(std::uint32_t clear,bool normal_depth) noexcept {
    return (clear&1u) ? (clear&0x400u)!=0 : normal_depth;
}
constexpr bool alpha_required(std::uint32_t clear,bool alpha_enabled) noexcept {
    return !(clear&1u) && alpha_enabled;
}
}
