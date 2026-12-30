#pragma once
#include <bit>
#include <cstdint>
#include <cstdio>
namespace psp::v1121 {
using U=std::uint32_t;using Q=std::uint64_t;
inline unsigned mode{};
enum Result:unsigned{Exit,Expected,Dispatch};
struct Stats{Q calls{},complete{},abort{},samples{},stack_ok{},state=1469598103934665603ull,stack=1469598103934665603ull;};
inline Stats stats{};
inline void word(Q&h,U v)noexcept{h^=v;h*=1099511628211ull;}
class Audit{
 U expected_{};bool pending_{},sample_{};
 public:
 ~Audit(){abort();}
 void begin(U target)noexcept{pending_=mode==1u||mode==2u;if(!pending_)return;expected_=target;sample_=(++stats.calls&127u)==1u;}
 void abort()noexcept{if(pending_){++stats.abort;pending_=false;}}
 template<class C,class M>void leave(U ret,const C&c,const M&m)noexcept{
  if(!pending_)return;if(ret!=expected_){abort();return;}pending_=false;++stats.complete;if(!sample_)return;++stats.samples;
  auto&h=stats.state;word(h,ret);for(auto v:c.gpr)word(h,v);word(h,c.hi);word(h,c.lo);word(h,c.pc);word(h,c.fcr31);
  for(auto v:c.fpr)word(h,std::bit_cast<U>(v));for(auto v:c.vfpu)word(h,std::bit_cast<U>(v));for(auto v:c.vfpu_ctrl)word(h,v);
  if(c.gpr[29]<512u)return;auto p=m.v403_span(c.gpr[29]-512u,656u);if(!p)return;
  ++stats.stack_ok;word(stats.stack,c.gpr[29]);for(unsigned i=0;i<656;++i)word(stats.stack,p.p[i]);
 }
};
inline void report(FILE*f){if(f)std::fprintf(f,"V1121 mode=%u calls=%llu complete=%llu abort=%llu samples=%llu stack_ok=%llu state=%016llx stack=%016llx\n",mode,(unsigned long long)stats.calls,(unsigned long long)stats.complete,(unsigned long long)stats.abort,(unsigned long long)stats.samples,(unsigned long long)stats.stack_ok,(unsigned long long)stats.state,(unsigned long long)stats.stack);}
}
