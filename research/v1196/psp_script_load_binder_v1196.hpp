#pragma once
#include "psp_sha256_v1014.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <span>
namespace psp::v1196 {
using U=std::uint32_t;using Q=std::uint64_t;using B=std::uint8_t;
using Key=std::array<B,32>;
struct Sha{
 std::array<U,8> h{0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u};
 std::array<B,64> buf{};std::size_t used{};Q bytes{};
 void update(std::span<const B>s){
  bytes+=s.size();while(!s.empty()){
   if(!used&&s.size()>=64u){auto n=s.size()/64u;for(std::size_t i=0;i<n;++i)psp::v1014::transform(h,s.data()+i*64u);s=s.subspan(n*64u);continue;}
   auto n=std::min<std::size_t>(64u-used,s.size());std::memcpy(buf.data()+used,s.data(),n);used+=n;s=s.subspan(n);
   if(used==64u){psp::v1014::transform(h,buf.data());used=0;}
  }
 }
 Key finish()const{
  auto h2=h;std::array<B,128> tail{};if(used)std::memcpy(tail.data(),buf.data(),used);tail[used]=0x80u;
  auto n=used<56u?64u:128u;auto bits=bytes*8u;for(unsigned i=0;i<8;++i)tail[n-1u-i]=static_cast<B>(bits>>(i*8u));
  psp::v1014::transform(h2,tail.data());if(n==128u)psp::v1014::transform(h2,tail.data()+64u);
  Key k{};for(unsigned i=0;i<8;++i)for(unsigned j=0;j<4;++j)k[i*4+j]=static_cast<B>(h2[i]>>(24u-8u*j));return k;
 }
};
template<class Identity,class Descriptor,std::size_t N,std::size_t D,class Registry,unsigned MaxCandidates=32>
class Binder{
 static_assert(N>0 && N<=65535u && D>0 && MaxCandidates>0);
 struct Pending{bool used{};U stack{},result{},src{},dst{},req{};};
 struct Stream{
  bool used{};U base{},next{},input{},output{};unsigned count{};
  std::array<std::uint16_t,MaxCandidates> candidates{};Sha in{},out{};
 };
 const Identity(&ids_)[N];const Descriptor(&desc_)[D];Registry&registry_;
 std::array<Pending,64> pending_{};
 std::array<Stream,16> streams_{};
 static U normalized(U address){return address&0x1fffffffu;}
 template<class M>static bool update_ram(const M&m,U addr,U count,Sha&sha){
  if(!count||count>(64u<<20)||Q(addr)+count>Q(UINT32_MAX)+1u)return false;
  while(count){auto n=std::min<U>(count,1024u);auto p=m.v403_span(addr,n);if(!p)return false;sha.update(std::span<const B>(p.p,n));addr+=n;count-=n;}
  return true;
 }
 template<class M>Stream* start(const M&m,U src,U dst,U in){
  auto n=std::min<U>(in,64u);if(!n)return nullptr;auto pre=m.v403_span(src,n);if(!pre)return nullptr;
  Stream*s=nullptr;for(auto&v:streams_)if(!v.used){s=&v;break;}if(!s)return nullptr;
  *s=Stream{};s->base=s->next=dst;
  for(unsigned i=0;i<N;++i){
   const auto&id=ids_[i];
   if(!id.prefix_size||id.prefix_size>n||id.descriptor>=D||id.input_bytes<in||!id.output_bytes)continue;
   if(std::memcmp(pre.p,id.prefix.data(),id.prefix_size)!=0)continue;
   if(s->count>=MaxCandidates){*s=Stream{};return nullptr;}
   s->candidates[s->count++]=static_cast<std::uint16_t>(i);
  }
  if(!s->count)return nullptr;s->used=true;return s;
 }
public:
 struct Stats{Q decoder_calls{},decoder_ends{},stream_starts{},bound{},hash_mismatch{},overflow_or_refused{},ambiguous_continuation{};};
 Stats stats{};
 Binder(const Identity(&ids)[N],const Descriptor(&desc)[D],Registry&registry):ids_(ids),desc_(desc),registry_(registry){}
 void clear(){for(auto&s:streams_)s=Stream{};for(auto&p:pending_)p=Pending{};registry_.clear();}
 void begin(U stack,U result,U src,U dst,U req){
  ++stats.decoder_calls;if(!req||req>(64u<<20)){++stats.overflow_or_refused;return;}
  for(auto&p:pending_)if(p.used&&p.stack==stack&&p.result==result){p.used=false;break;}
  for(auto&p:pending_)if(!p.used){p={true,stack,result,src,dst,req};return;}
  ++stats.overflow_or_refused;
 }
 template<class M>bool finish(const M&m,U stack,U result,U src_end,U dst_end){
  ++stats.decoder_ends;Pending p{};bool found=false;
  for(auto&v:pending_)if(v.used&&v.stack==stack&&v.result==result){p=v;v.used=false;found=true;break;}
  if(!found||src_end<p.src||dst_end<p.dst)return false;
  U in=src_end-p.src,out=dst_end-p.dst;
  if(out)registry_.unbind(p.dst,out); // actual original decoder wrote this range
  if(!in||!out||in>p.req+65u||out>(64u<<20))return false;
  U src=normalized(p.src),dst=normalized(p.dst);
  if(Q(src)<Q(dst)+out&&Q(dst)<Q(src)+in)return false;
  Stream*s=nullptr;
  for(auto&v:streams_)if(v.used&&v.next==dst){
   if(s){s->used=false;v.used=false;++stats.ambiguous_continuation;return false;}
   s=&v;
  }
  if(!s){s=start(m,p.src,dst,in);if(!s)return false;++stats.stream_starts;}
  if(Q(s->input)+in>(64u<<20)||Q(s->output)+out>(64u<<20)||Q(dst)+out>Q(UINT32_MAX)){s->used=false;return false;}
  U ni=s->input+in,no=s->output+out;unsigned viable=0;
  for(unsigned i=0;i<s->count;++i){
   const auto&id=ids_[s->candidates[i]];
   if(ni<=id.input_bytes&&no<=id.output_bytes)s->candidates[viable++]=s->candidates[i];
  }
  s->count=viable;
  if(!viable||!update_ram(m,p.src,in,s->in)||!update_ram(m,p.dst,out,s->out)){s->used=false;++stats.overflow_or_refused;return false;}
  s->input=ni;s->output=no;s->next=dst+out;
  bool completed=false;viable=0;
  for(unsigned i=0;i<s->count;++i){
   const auto&id=ids_[s->candidates[i]];
   if(ni==id.input_bytes&&no==id.output_bytes){
    completed=true;const auto&d=desc_[id.descriptor];
    if(id.output_sha==d.identity&&d.archive.file_info_bytes==no&&s->in.finish()==id.input_sha&&s->out.finish()==id.output_sha){
     bool bound=registry_.bind(s->base,no,d.archive,true);s->used=false;if(bound)++stats.bound;return bound;
    }
   }else if(ni<id.input_bytes&&no<id.output_bytes)s->candidates[viable++]=s->candidates[i];
  }
  s->count=viable;if(!viable){s->used=false;if(completed)++stats.hash_mismatch;}
  return false;
 }
};
}
