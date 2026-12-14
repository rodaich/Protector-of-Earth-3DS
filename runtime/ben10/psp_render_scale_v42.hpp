#pragma once
#include <cstdint>
// Render-target size alone changes. Guest coordinates, framebuffer stride,
// CPU scanout and texture UVs keep their original logical 512-pixel domain.
namespace psp::v42 {
constexpr std::uint32_t logical_size=512;
constexpr std::uint32_t physical_size(bool half) noexcept {return half?256u:logical_size;}
constexpr std::uint32_t lower(std::uint32_t point,bool half) noexcept {
    return half?(point>logical_size?logical_size:point)/2u:point;
}
constexpr std::uint32_t upper(std::uint32_t point,bool half) noexcept {
    return half?((point>logical_size?logical_size:point)+1u)/2u:point;
}
}
