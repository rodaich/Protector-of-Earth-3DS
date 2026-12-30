#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
namespace psp::v946 {
// Diagnostic region only; builder-supplied atlas is always verified separately.
// Watch RAM offsets (canonical PSP physical addresses minus 0x08000000).
template<std::uint32_t Start,std::uint32_t Bytes> class Watch {
 static constexpr std::uint32_t first=Start&~4095u,last=(Start+Bytes+4095u)&~4095u;
 static constexpr std::size_t pages=(last-first)/4096u;
 std::array<std::atomic<unsigned char>,pages> states_{};
 std::array<std::atomic<unsigned char>,pages> origin_{};
 // 1=dirty, 2=possibly escaped mutable pointer, permanent.
 __attribute__((cold,noinline)) void write_slow(std::uint32_t a,std::size_t n,unsigned char bits,unsigned char reason=0) noexcept {
  if(!n||a>=last||std::uint64_t(a)+n<=first)return;
  const auto lo=std::max(a,first);const auto hi=std::min<std::uint64_t>(std::uint64_t(a)+n,last);
  for(auto i=(lo-first)>>12;i<=((hi-1-first)>>12);++i){states_[i].fetch_or(bits,std::memory_order_relaxed);if(reason)origin_[i].fetch_or(reason,std::memory_order_relaxed);}
 }
public:
 static constexpr auto begin=Start,size=Bytes,page_base=first,page_count=pages;
 Watch(){for(auto&x:states_)x.store(1,std::memory_order_relaxed);}
 template<unsigned W> __attribute__((always_inline)) inline void fast(std::uint32_t a) noexcept {
  static_assert(W>0&&W<=16);
  if(__builtin_expect(a-(first-(W-1))<last-first+(W-1),0))write_slow(a,W,1);
 }
 void mark(std::uint32_t a,std::size_t n) noexcept {write_slow(a,n,1);}
 void expose(std::uint32_t a,std::size_t n,unsigned char reason=1u) noexcept {write_slow(a,n,3,reason);}
 unsigned origin(std::size_t i)const noexcept{return i<pages?origin_[i].load(std::memory_order_relaxed):0u;}
 // Only owner while all guest writers are stopped. Never clears exposures.
 unsigned take(std::size_t i) noexcept {if(i>=pages)return 2;auto s=states_[i].load(std::memory_order_relaxed);return (s==1)?states_[i].fetch_and(2,std::memory_order_relaxed):s;}
};
using LocalWatch=Watch<147513152u-0x08000000u,883648u>;
}
