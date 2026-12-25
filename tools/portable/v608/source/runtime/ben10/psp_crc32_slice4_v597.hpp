#pragma once
#include <array>
#include <cstdint>
#include <cstring>
namespace ben10::atrac_detail::v597 {
inline constexpr auto tables=[](){
 std::array<std::array<std::uint32_t,256>,4> t{};
 for(unsigned i=0;i<256;++i){
  std::uint32_t x=i;
  for(unsigned j=0;j<8;++j)x=(x>>1)^((x&1)?0xedb88320u:0u);
  t[0][i]=x;
 }
 for(unsigned j=1;j<4;++j)
  for(unsigned i=0;i<256;++i){
   const auto x=t[j-1][i];t[j][i]=(x>>8)^t[0][x&255u];
  }
 return t;
}();
inline std::uint32_t crc32(const std::uint8_t* p,unsigned n) noexcept {
 auto x=~std::uint32_t(0);
 // Assemble explicitly for unaligned accesses and non-little-endian test hosts.
 for(;n>=4;n-=4,p+=4){
  std::uint32_t y;
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
  std::memcpy(&y,p,4);
#else
  y=std::uint32_t(p[0]) | (std::uint32_t(p[1])<<8) |
    (std::uint32_t(p[2])<<16) | (std::uint32_t(p[3])<<24);
#endif
  x ^= y;
  x=tables[3][x&255u]^tables[2][(x>>8)&255u]^tables[1][(x>>16)&255u]^tables[0][x>>24];
 }
 while(n--){x=(x>>8)^tables[0][(x^*p++)&255u];}
 return ~x;
}
}
