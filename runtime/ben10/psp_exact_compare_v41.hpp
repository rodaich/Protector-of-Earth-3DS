#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
namespace psp::v41 {
// Exact equality; aligned ARM11 loads, no speculative reads across the span.
// GCC can use word loads without byte-wise comparison on ARM.
inline bool equal_bytes(const void* lhs,const void* rhs,std::size_t n) noexcept {
    auto* a=static_cast<const std::uint8_t*>(lhs);
    auto* b=static_cast<const std::uint8_t*>(rhs);
#if (defined(__arm__) && !defined(__aarch64__)) || defined(PSP_V41_FORCE_WORD_COMPARE)
    if(((reinterpret_cast<std::uintptr_t>(a)|reinterpret_cast<std::uintptr_t>(b))&3u)==0u) {
        a=static_cast<const std::uint8_t*>(__builtin_assume_aligned(a,4));
        b=static_cast<const std::uint8_t*>(__builtin_assume_aligned(b,4));
        while(n>=32u) {
            std::uint32_t x[8],y[8];std::memcpy(x,a,32);std::memcpy(y,b,32);
            if((x[0]^y[0])|(x[1]^y[1])|(x[2]^y[2])|(x[3]^y[3])|
               (x[4]^y[4])|(x[5]^y[5])|(x[6]^y[6])|(x[7]^y[7]))return false;
            a+=32;b+=32;n-=32;
        }
    }
#endif
    return n==0||std::memcmp(a,b,n)==0;
}
}
