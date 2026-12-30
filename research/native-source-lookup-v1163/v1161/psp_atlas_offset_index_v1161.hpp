#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstddef>
#include <limits>
namespace psp::v1161 {
// Immutable inverse index. Equal offsets retain original order, so an exact
// match returns the same first descriptor as the existing key-sorted scan.
template<std::size_t Max=768> class OffsetIndex{
 static_assert(Max<=std::numeric_limits<std::uint16_t>::max());
 std::array<std::uint16_t,Max> ids_{};
 std::size_t size_{};
 public:
 static constexpr unsigned invalid=~0u;
 template<class Offset>bool build(std::size_t n,Offset&&offset)noexcept{
  size_=0;if(n>Max)return false;
  for(std::size_t i=0;i<n;++i)ids_[i]=static_cast<std::uint16_t>(i);
  std::sort(ids_.begin(),ids_.begin()+n,[&](auto a,auto b){const auto x=offset(a),y=offset(b);return x!=y?x<y:a<b;});
  size_=n;return true;
 }
 template<class Offset,class Matches>unsigned find(std::uint32_t target,Offset&&offset,Matches&&matches)const noexcept{
  auto end=ids_.begin()+size_;
  auto it=std::lower_bound(ids_.begin(),end,target,[&](auto a,auto value){return offset(a)<value;});
  for(;it!=end&&offset(*it)==target;++it)if(matches(*it))return *it;
  return invalid;
 }
};
}
