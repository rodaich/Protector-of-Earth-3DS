#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace ben10::atrac_detail::v639 {
inline bool enabled=false;
inline std::uint64_t opened=0,rejected=0,raw_records=0,compressed_records=0,stored_bytes=0,decode_failures=0;
// Small bounded standard LZ4 block decoder, no extra runtime dependency.
// Returns false on malformed input or anything except the exact output size.
inline bool decompress(const std::uint8_t*src,std::size_t n,std::uint8_t*dst,std::size_t expected)noexcept{
 if(!src||!dst)return false;
 std::size_t i=0,o=0;
 auto extend=[&](std::size_t&len)noexcept{
  for(;;){if(i>=n)return false;const unsigned b=src[i++];if(len>expected||b>expected-len)return false;len+=b;if(b!=255)return true;}
 };
 while(i<n){
  const auto token=src[i++];std::size_t lit=token>>4;
  if(lit==15&&!extend(lit))return false;
  if(lit>n-i||lit>expected-o)return false;
  std::memcpy(dst+o,src+i,lit);i+=lit;o+=lit;
  if(i==n)return o==expected;
  if(n-i<2)return false;
  const unsigned offset=src[i]|(unsigned(src[i+1])<<8u);i+=2;
  if(!offset||offset>o)return false;
  std::size_t len=token&15u;
  if(len==15&&!extend(len))return false;
  if(len>expected-o||4>expected-o-len)return false;
  len+=4;
  auto*d=dst+o;const auto*p=d-offset;
  if(offset>=len)std::memcpy(d,p,len);
  else if(offset==1)std::memset(d,p[0],len);
  else{
   // Expand overlapping match chunks; each memcpy source/destination is
   // disjoint, and previous expanded bytes are available for the next.
   std::size_t left=len;
   while(left){const auto take=left<offset?left:offset;std::memcpy(d,p,take);d+=take;p+=take;left-=take;}
  }
  o+=len;
 }
 return false;
}
inline void unshuffle(const std::uint8_t*src,std::uint8_t*out)noexcept{
 // 4096 little-endian interleaved signed 16-bit samples, unchanged bits.
 for(unsigned i=0;i<4096;i+=4){
  std::uint32_t a,b;std::memcpy(&a,src+i,4);std::memcpy(&b,src+4096+i,4);
  const std::uint32_t x=(a&255u)|((b&255u)<<8)|((a&0xff00u)<<8)|((b&0xff00u)<<16);
  const std::uint32_t y=((a>>16)&255u)|((b>>8)&0xff00u)|((a>>8)&0xff0000u)|(b&0xff000000u);
  std::memcpy(out+2*i,&x,4);std::memcpy(out+2*i+4,&y,4);
 }
}
}
