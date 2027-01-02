#pragma once
// Exact interval grouping for first-containing target precedence and per-byte seq.
#include <cstdint>
#include <cstddef>
#include <algorithm>
namespace psp::v13bulk {
template<class Targets,class Length,class Publish>
inline void target_run(Targets&targets,std::uint64_t&seq,std::uint32_t address,std::size_t count,Length bytes,Publish publish){
 const std::uint64_t end=std::uint64_t(address)+count;std::uint64_t pos=address;
 while(pos<end){auto*hit=static_cast<typename Targets::value_type*>(nullptr);auto next=end;
  for(auto&t:targets){const auto a=std::uint64_t(t.address),b=a+bytes(t);if(a>pos)next=std::min(next,a);if(b>pos)next=std::min(next,b);if(!hit&&a<=pos&&pos<b)hit=&t;}
  if(hit){seq+=next-pos;publish(*hit,seq);}pos=next;
 }
}
}
