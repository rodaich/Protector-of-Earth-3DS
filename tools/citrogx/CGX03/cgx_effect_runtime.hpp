#pragma once
#include <cstdint>
namespace cgx03 { void configure(unsigned); struct Stats { std::uint64_t admitted,failed; }; Stats stats(); }
