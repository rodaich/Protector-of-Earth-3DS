#pragma once
#include <cstdint>
namespace ben10::atrac_detail::v578 {
struct Stats{std::uint64_t hits{},bytes{},replay_frames{},fallbacks{},failures{};};
inline Stats stats;
inline bool enabled=false;
}
