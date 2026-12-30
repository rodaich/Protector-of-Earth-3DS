#pragma once
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
namespace psp::v1118 {
using U=std::uint32_t;using Q=std::uint64_t;
inline unsigned mode{};
enum Result:unsigned{Exit,Expected,Dispatch};
struct Row{Q calls{},completed{},aborted{},samples{},stack_ok{},state=1469598103934665603ull,stack=1469598103934665603ull;};
inline std::array<Row,2> stats{};
inline void word(Q&h,U v)noexcept{h^=v;h*=1099511628211ull;}
class Audit{
 unsigned group_{};U expected_{};bool sample_{},pending_{};
 public:
 void begin(unsigned group,U ret)noexcept{
  pending_=mode==1u||mode==2u;if(!pending_)return;
  group_=group;expected_=ret;auto&r=stats[group];++r.calls;sample_=(r.calls&127u)==1u;
 }
 void abort()noexcept{if(pending_){++stats[group_].aborted;pending_=false;}}
 ~Audit(){abort();}
 template<class C,class M>void leave(U target,const C&c,const M&m)noexcept{
  if(!pending_)return;if(target!=expected_){abort();return;}
  auto&r=stats[group_];++r.completed;pending_=false;if(!sample_)return;
  ++r.samples;auto&h=r.state;word(h,target);for(auto v:c.gpr)word(h,v);word(h,c.hi);word(h,c.lo);word(h,c.pc);word(h,c.fcr31);
  for(auto v:c.fpr)word(h,std::bit_cast<U>(v));for(auto v:c.vfpu)word(h,std::bit_cast<U>(v));for(auto v:c.vfpu_ctrl)word(h,v);
  if(c.gpr[29]<256u)return;auto span=m.v403_span(c.gpr[29]-256u,400u);if(!span)return;
  ++r.stack_ok;word(r.stack,c.gpr[29]);for(unsigned i=0;i<400;++i)word(r.stack,span.p[i]);
 }
};
inline void report(FILE*f)noexcept{
 if(!f)return;std::fprintf(f,"V1118 mode=%u\n",mode);for(unsigned i=0;i<stats.size();++i){const auto&r=stats[i];std::fprintf(f,"group=%u calls=%llu completed=%llu aborted=%llu samples=%llu stack_ok=%llu state=%016llx stack=%016llx\n",i,(unsigned long long)r.calls,(unsigned long long)r.completed,(unsigned long long)r.aborted,(unsigned long long)r.samples,(unsigned long long)r.stack_ok,(unsigned long long)r.state,(unsigned long long)r.stack);}
}
}
