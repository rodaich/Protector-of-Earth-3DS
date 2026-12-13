#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace ben10::v23 {
// PSP reference truncates the two products independently. Do not combine the
// numerators; that would change the channel by one for some alpha values.
inline std::uint8_t alpha_blend_channel(unsigned s,unsigned d,unsigned a) {
    return static_cast<std::uint8_t>(s*a/255u+d*(255u-a)/255u);
}

// Mirror nearest-neighbour coordinates without changing arithmetic order.
// Reject nonfinite/out-of-range inputs rather than introducing undefined casts.
inline bool texel_row(float v, unsigned height, bool clamp, int &row) {
    if (!height || height>1024 || !std::isfinite(v) ||
        v < -2147483648.0f || v >= 2147483648.0f) return false;
    const auto i=static_cast<std::int32_t>(std::floor(v));
    if(clamp) row=i<0?0:i>=static_cast<int>(height)?static_cast<int>(height)-1:i;
    else row=static_cast<int>(static_cast<unsigned>(i)&(height-1u));
    return true;
}
// Per-sprite only. Caller proves source cannot overlap either target and that
// no replacements or depth tests are active. Cache is recreated on every sprite.
struct SpriteRow {
    using Color=std::array<std::uint8_t,4>;
    std::array<Color,1024> colors;
    int last=-1;
    template<class Shade> bool prepare(int row,unsigned width,Shade shade) {
        if(row<0 || !width || width>colors.size()) return false;
        if(last==row) return true;
        for(unsigned i=0;i<width;++i) colors[i]=shade(i);
        last=row;return false;
    }
};
}
