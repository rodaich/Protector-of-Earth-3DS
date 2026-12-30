#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include "psp_equal_v58.hpp"
// Lossless exact source byte cache codec. Fixed 64-byte blocks, literal runs
// copied in order, uniform block runs store one byte per block. Pure equality
// reader never allocates or reconstructs the original texture.
namespace psp::v1155 {
inline constexpr unsigned Block=64,MaxRun=128;
inline bool uniform(const std::uint8_t*p)noexcept{
 const std::uint32_t v=std::uint32_t(p[0])*0x01010101u;std::uint32_t diff=0;
 for(unsigned i=0;i<Block;i+=4){std::uint32_t x;std::memcpy(&x,p+i,4);diff|=x^v;}return diff==0;
}
inline bool equal_uniform(const std::uint8_t*p,std::uint8_t b)noexcept{
 const std::uint32_t v=std::uint32_t(b)*0x01010101u;std::uint32_t diff=0;
 for(unsigned i=0;i<Block;i+=4){std::uint32_t x;std::memcpy(&x,p+i,4);diff|=x^v;}return diff==0;
}
inline std::size_t measure(const std::uint8_t*p,std::size_t n)noexcept{
 if(!p||n<Block)return n;
 std::size_t count=n/Block,at=0,size=n%Block;
 while(at<count){const bool u=uniform(p+at*Block);std::size_t run=1;while(run<MaxRun&&at+run<count&&uniform(p+(at+run)*Block)==u)++run;
  size+=1+run*(u?1u:Block);at+=run;}
 return size;
}
inline bool encode(const std::uint8_t*p,std::size_t n,std::uint8_t*out,std::size_t cap)noexcept{
 if(!p||!out)return false;std::size_t count=n/Block,at=0,pos=0;
 while(at<count){bool u=uniform(p+at*Block);std::size_t run=1;while(run<MaxRun&&at+run<count&&uniform(p+(at+run)*Block)==u)++run;
  const auto need=1+run*(u?1u:Block);if(need>cap-pos)return false;out[pos++]=static_cast<std::uint8_t>((u?128u:0u)|(run-1));
  if(u){for(std::size_t j=0;j<run;++j)out[pos++]=p[(at+j)*Block];}
  else{std::memcpy(out+pos,p+at*Block,run*Block);pos+=run*Block;}at+=run;}
 const auto tail=n%Block;if(tail>cap-pos)return false;std::memcpy(out+pos,p+count*Block,tail);return pos+tail==cap;
}
inline bool equal(const std::uint8_t*packed,std::size_t size,const std::uint8_t*raw,std::size_t n)noexcept{
 if(!packed||!raw)return false;
 std::size_t count=n/Block,at=0,pos=0;
 while(at<count){if(pos>=size)return false;const auto tag=packed[pos++];const std::size_t run=(tag&127u)+1u;if(run>count-at)return false;
  if(tag&128u){if(run>size-pos)return false;for(std::size_t j=0;j<run;++j)if(!equal_uniform(raw+(at+j)*Block,packed[pos+j]))return false;pos+=run;}
  else{const auto bytes=run*Block;if(bytes>size-pos||!psp::v58::equal(packed+pos,raw+at*Block,bytes))return false;pos+=bytes;}at+=run;}
 const auto tail=n%Block;return tail==size-pos&&(!tail||!std::memcmp(packed+pos,raw+count*Block,tail));
}
}
