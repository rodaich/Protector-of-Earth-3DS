#pragma once
#include <algorithm>
#include <cstddef>
#ifdef PSP_V482_ADAPTIVE_CORE3
#include "psp_core3_balance_v482.hpp"
#endif
namespace psp::v450 {
enum class Mode:unsigned {Off,Legacy,Wide,Half,Adaptive};
inline Mode mode=Mode::Off;
inline bool active=false; // owner only, set after actual core3 startup
inline std::size_t tail(std::size_t n)noexcept {
#ifdef PSP_V482_ADAPTIVE_CORE3
 if(active&&mode==Mode::Adaptive)return psp::v482::balance.tail(n);
#endif
#ifdef PSP_V452_CORE3_HALF
 if(active&&mode==Mode::Half)return std::min<std::size_t>(n/2u,768u<<10);
#endif
 return active&&mode==Mode::Wide?std::min<std::size_t>(n/3u,512u<<10):std::min<std::size_t>(n/4u,256u<<10);
}
}
