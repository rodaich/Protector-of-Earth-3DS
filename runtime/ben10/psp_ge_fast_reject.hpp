#pragma once
#include <cstdint>
namespace ben10 {
// Return true only if every possible fragment is rejected before any
// color/depth write. Stencil and clear semantics stay on the reference path.
inline constexpr bool ge_draw_has_no_effect(std::uint32_t clear, std::uint32_t stencil,
                                             std::uint32_t alpha_enable, std::uint32_t alpha_test) {
    if ((clear & 1u) || (stencil & 1u) || !(alpha_enable & 1u)) return false;
    const auto func = alpha_test & 7u;
    const auto mask = (alpha_test >> 16u) & 255u;
    const auto ref = ((alpha_test >> 8u) & 255u) & mask;
    return func == 0u || (func == 3u && mask == 0u) ||
           (func == 4u && ref == 0u) || (func == 6u && ref == mask);
}
}
