#pragma once
#include <cstdint>
namespace cgx01 {
// Set once before worker creation. 0=library; 1=paired audit; 2=direct.
void configure(unsigned mode);
struct Stats { std::uint64_t admitted,refused,failed; };
Stats stats();
}
