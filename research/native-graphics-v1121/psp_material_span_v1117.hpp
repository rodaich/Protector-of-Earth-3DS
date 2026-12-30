#pragma once
#include <cstdint>
#include <cstdio>
#include <utility>
namespace psp::v1117 {
using U=std::uint32_t;using Q=std::uint64_t;
inline unsigned mode{};
inline bool revoked{};inline U sequence{};
struct Stats{Q roots{},shape{},queries{},hits{},new_span{},refused{},audits{},mismatch{};};
inline Stats stats{};
template<class M>class Cache{
 using S=decltype(std::declval<const M&>().v403_span(0u,52u));
 S span_{};U first_{},end_{},base_{~0u};bool armed_{};
 public:
 void root(U first,U end)noexcept{
  armed_=false;base_=~0u;span_={};if(!mode||revoked)return;
  if(mode==1u)++stats.roots;
  if((first|end)&3u||end<first||!first||end-first>128u*52u||(end-first)%52u||
     ((first^end)&0xe0000000u))return;
  first_=first;end_=end;armed_=first<end;
  if(mode==1u&&armed_)++stats.shape;
 }
 void finish()noexcept{armed_=false;base_=~0u;span_={};}
 template<unsigned W,unsigned D,class F>__attribute__((always_inline))auto load(const M&m,U ptr,F&&original)noexcept(noexcept(original())){
  static_assert((W==1||W==2||W==4)&&D+W<=52);
  using R=decltype(original());
  if(!armed_||revoked)return original();
  if(mode==1u)++stats.queries;
  if(ptr!=base_){
   base_=ptr;span_={};
   if(ptr>=first_&&ptr<end_&&(ptr-first_)%52u==0u){span_=m.v403_span(ptr,52u);if(mode==1u&&span_)++stats.new_span;}
  }
  if(!span_){if(mode==1u)++stats.refused;return original();}
  const R value=static_cast<R>(span_.template scalar_load<W,D>());
  if(mode==1u){++stats.hits;++stats.audits;const R ref=original();if(ref!=value){++stats.mismatch;revoked=true;}return ref;}
  if(mode==2u&&((++sequence&255u)==0u)){++stats.audits;const R ref=original();if(ref!=value){++stats.mismatch;revoked=true;return ref;}}
  return value;
 }
};
inline void report(FILE*f){if(f)std::fprintf(f,"V1117 mode=%u roots=%llu shape=%llu queries=%llu hits=%llu new_span=%llu refused=%llu audits=%llu mismatch=%llu revoked=%u\n",mode,(unsigned long long)stats.roots,(unsigned long long)stats.shape,(unsigned long long)stats.queries,(unsigned long long)stats.hits,(unsigned long long)stats.new_span,(unsigned long long)stats.refused,(unsigned long long)stats.audits,(unsigned long long)stats.mismatch,revoked?1u:0u);}
}
