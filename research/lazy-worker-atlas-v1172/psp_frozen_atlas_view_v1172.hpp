#pragma once
#include <cstdint>
#include <cstddef>
namespace psp::v1172 {
// Immutable process-lifetime atlas bytes; a stale guest base is not an
// authority. Every selected slice still compares against paused live RAM.
struct View{
 std::uint32_t begin{},end{};const std::uint8_t* data{};
 explicit operator bool()const noexcept{return data&&begin<end;}
 const std::uint8_t* candidate(std::uint32_t a,std::size_t n)const noexcept{
  const auto c=a&0x1fffffffu;
  if(!data||!n||c<begin||c>=end||n>end-c)return nullptr;
  return data+(c-begin);
 }
 static const std::uint8_t* lookup(const void*o,std::uint32_t a,std::size_t n)noexcept{return static_cast<const View*>(o)->candidate(a,n);}
};
}
