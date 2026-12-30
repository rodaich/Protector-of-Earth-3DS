#pragma once
#include "psp_sha256_v1014.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <span>
namespace psp::v1190 {
using U=std::uint32_t;using Q=std::uint64_t;using B=std::uint8_t;
struct ShaStream {
 std::array<U,8> h{0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
 std::array<B,64> buf{};std::size_t used{};Q bytes{};
 void update(std::span<const B> s){
  bytes+=s.size();
  while(!s.empty()){
   if(!used&&s.size()>=64u){auto full=s.size()/64u;for(std::size_t i=0;i<full;++i)psp::v1014::transform(h,s.data()+i*64u);s=s.subspan(full*64u);continue;}
   auto n=std::min<std::size_t>(64u-used,s.size());std::memcpy(buf.data()+used,s.data(),n);used+=n;s=s.subspan(n);
   if(used==64u){psp::v1014::transform(h,buf.data());used=0;}
  }
 }
 std::array<char,65> finish()const{
  auto h2=h;std::array<B,128> tail{};if(used)std::memcpy(tail.data(),buf.data(),used);tail[used]=0x80u;
  auto n=used<56u?64u:128u;auto bits=bytes*8u;
  for(unsigned i=0;i<8;++i)tail[n-1u-i]=static_cast<B>(bits>>(i*8u));
  psp::v1014::transform(h2,tail.data());if(n==128u)psp::v1014::transform(h2,tail.data()+64u);
  std::array<char,65> result{};constexpr char hex[]="0123456789abcdef";
  for(unsigned i=0;i<8;++i)for(unsigned j=0;j<8;++j)result[i*8+j]=hex[(h2[i]>>(28u-4u*j))&15u];
  return result;
 }
};
template<class M>bool digest_range(const M&m,U addr,U bytes,std::array<char,65>&out){
 if(!bytes||bytes>(64u<<20)||Q(addr)+bytes>Q(UINT32_MAX)+1u)return false;
 ShaStream sha;
 while(bytes){
  const auto n=std::min<U>(bytes,1024u);auto span=m.v403_span(addr,n);
  if(!span)return false;sha.update(std::span<const B>(span.p,n));addr+=n;bytes-=n;
 }
 out=sha.finish();return true;
}
struct Pending{bool used{};U stack{},result{},src{},dst{},req{},frame{};};
inline std::array<Pending,64> pending{};
inline bool active{};inline U frame{};
inline Q calls{},ends{},rows{},refused{},overlap{},unmatched{};
inline FILE*file{};
inline bool open(){
 if(file)return true;file=std::fopen("sdmc:/3ds/psp-iso/v1190-load-bind.tsv","wb");if(!file)return false;
 std::fputs("frame\tresult\tsrc\tdst\trequested\tconsumed\tproduced\tprefix_sha\tinput_sha\toutput_sha\n",file);return true;
}
template<class C>void begin(const C&c){
 if(!active)return;++calls;
 const U src=c.gpr[7],dst=c.gpr[5],req=c.gpr[6],stack=c.gpr[29],result=c.gpr[4];
 if(!req||req>(64u<<20)||!open()){++refused;return;}
 for(auto&v:pending)if(v.used&&v.stack==stack&&v.result==result){v.used=false;++unmatched;break;}
 for(auto&v:pending)if(!v.used){v={true,stack,result,src,dst,req,frame};return;}
 ++refused;
}
template<class C,class M>void finish(const C&c,const M&m){
 if(!active)return;++ends;
 const U stack=c.gpr[29]+64u,result=c.gpr[16],src_end=c.gpr[18],dst_end=c.gpr[17];
 for(auto&v:pending)if(v.used&&v.stack==stack&&v.result==result){
  v.used=false;
  if(src_end<v.src||dst_end<v.dst){++refused;return;}
  U in=src_end-v.src,out=dst_end-v.dst;
  if(!in||!out||in>v.req+65u||out>(64u<<20)){++refused;return;}
  auto i0=v.src&0x1fffffffu,o0=v.dst&0x1fffffffu;
  if(Q(i0)<Q(o0)+out&&Q(o0)<Q(i0)+in){++overlap;return;}
  std::array<char,65> pre{},ih{},oh{};
  if(!digest_range(m,v.src,std::min<U>(in,16u),pre)||!digest_range(m,v.src,in,ih)||!digest_range(m,v.dst,out,oh)){++refused;return;}
  std::fprintf(file,"%lu\t%08lx\t%08lx\t%08lx\t%lu\t%lu\t%lu\t%s\t%s\t%s\n",
    (unsigned long)v.frame,(unsigned long)result,(unsigned long)v.src,(unsigned long)v.dst,(unsigned long)v.req,(unsigned long)in,(unsigned long)out,pre.data(),ih.data(),oh.data());
  ++rows;return;
 }
 ++unmatched;
}
inline void close(){if(file){std::fclose(file);file=nullptr;}}
}
