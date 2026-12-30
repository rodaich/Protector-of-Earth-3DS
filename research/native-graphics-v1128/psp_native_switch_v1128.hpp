#pragma once
#include <cstdint>
#include <cstdio>
#include "psp_split_graphics_root_v1121.hpp"
namespace psp::v1128 {
inline std::uint64_t known[2]{};
inline __attribute__((always_inline)) void note(unsigned i)noexcept{if(psp::v1121::mode==2u)++known[i];}
inline void report(FILE*f)noexcept{if(f)std::fprintf(f,"V1128 known0=%llu known1=%llu\n",(unsigned long long)known[0],(unsigned long long)known[1]);}
}
