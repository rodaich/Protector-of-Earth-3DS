#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
namespace ben10::media_v15 {
inline std::atomic<std::uint32_t> video_frames{0};
struct Chroma { int r,g,b; };
inline Chroma chroma(int u,int v,bool full) noexcept {
    return {(full?359:409)*v, -(full?88:100)*u-(full?183:208)*v,(full?454:516)*u};
}
inline std::uint8_t channel(int l,int c) noexcept {
    return static_cast<std::uint8_t>(std::clamp((l+c+128)>>8,0,255));
}
}
