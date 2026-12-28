#pragma once
#ifdef PSP_V932_AUDIO_ORDER
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <limits>
#include <cstring>
#include <bit>
namespace psp::v476 {
namespace v823 {
// Audio worker only; mode set before startup and summary read after join.
inline unsigned mode=0; // 0 baseline, 1 audit, 2 fast
inline bool revoked=false;
inline std::uint64_t(*clock)() noexcept=nullptr;
struct Stats {std::uint64_t grains{},candidates{},full_terms{},actual_terms{},pruned{},audits{},failures{},search_ticks{},clock_pairs{},clock_bad{};};
inline Stats stats{};
}

namespace v825 {
inline unsigned mode=0; // 0 scalar V823, 1 audit, 2 packed
inline bool revoked=false;
struct Stats {std::uint64_t grains{},pairs{},audits{},failures{};};inline Stats stats{};
__attribute__((always_inline)) inline std::uint32_t scalar(const std::int16_t*a,const std::int16_t*b,std::uint32_t sum)noexcept{
 const int x=int(a[0])-int(b[0]),y=int(a[1])-int(b[1]);
 return sum+std::uint32_t(x<0?-x:x)+std::uint32_t(y<0?-y:y);
}
__attribute__((always_inline)) inline std::uint32_t packed(const std::int16_t*a,const std::int16_t*b,std::uint32_t sum)noexcept{
#if defined(__arm__) && !defined(__thumb__) && defined(__ARM_ARCH) && __ARM_ARCH>=6
 std::uint32_t x,y,hi,lo,mag;std::memcpy(&x,a,4);std::memcpy(&y,b,4);
 asm volatile("ssub16 %[mag], %[x], %[y]\n\t"
 "sel %[hi], %[x], %[y]\n\t"
 "sel %[lo], %[y], %[x]\n\t"
 "usub16 %[mag], %[hi], %[lo]\n\t"
 "uxtah %[sum], %[sum], %[mag]\n\t"
 "uxtah %[sum], %[sum], %[mag], ror #16\n\t"
 :[sum]"+&r"(sum),[hi]"=&r"(hi),[lo]"=&r"(lo),[mag]"=&r"(mag)
 :[x]"r"(x),[y]"r"(y):"cc");
 return sum;
#else
 return scalar(a,b,sum);
#endif
}
}
namespace v932 {
inline unsigned mode=0; // 0 current, 2 nominal center, 3 history center, 4 history + salience
inline bool audit{},revoked{};
struct Stats{std::uint64_t grains{},pairs{},audits{},failures{},pruned{};};inline Stats stats{};
inline unsigned magnitude(std::int16_t w)noexcept{int x=w;return unsigned(x<0?-x:x);}
inline void salience(const std::int16_t*tail,std::array<unsigned char,64>&order)noexcept{
 std::array<unsigned,64> strength{};unsigned peak=0;
 for(unsigned i=0;i<64;++i){
  unsigned k=i*8;unsigned v=magnitude(tail[k])+magnitude(tail[k+1]);
  if(i){int a=int(tail[k])-int(tail[k-8]),b=int(tail[k+1])-int(tail[k-7]);v+=unsigned(a<0?-a:a)+unsigned(b<0?-b:b);}
  strength[i]=v;peak=std::max(peak,v);
 }
 unsigned width=std::bit_width(peak),shift=width>3?width-3:0;
 std::array<unsigned,8> count{},at{};
 for(auto v:strength)++count[std::min(7u,v>>shift)];
 unsigned n=0;for(int i=7;i>=0;--i){at[i]=n;n+=count[i];}
 for(unsigned i=0;i<64;++i)order[at[std::min(7u,strength[i]>>shift)]++]=static_cast<unsigned char>(i);
}
}
// Streaming stereo overlap-add retimer. Consumes existing PCM only, never
// fills a missing input gap. Fixed-capacity, bounded search, no audio synthesis.
class Stretch {
public:
 static constexpr unsigned Grain=1024,Overlap=256,Hop=Grain-Overlap,Search=128,Capacity=8192;
 using Sample=std::int16_t;
 bool push(const Sample* pcm,unsigned frames) noexcept {
  if(frames>Capacity-(end_-begin_))return false;
  for(unsigned i=0;i<frames;++i){auto j=(end_+i)%Capacity*2;data_[j]=pcm[2*i];data_[j+1]=pcm[2*i+1];}
  end_+=frames;input_+=frames;return true;
 }
 // Rate Q16 is guest logical time divided by wall time. No fast-forward
 // or pitch transposition; only 0.5..1.0 and caller handles intentional gaps.
 void set_rate(unsigned rate_q16)noexcept{rate_=std::clamp(rate_q16,32768u,65536u);}
 unsigned produce(Sample* out,unsigned limit) noexcept {
  if(limit<Hop)return 0;
  if(!primed_){
   if(end_-begin_<Grain)return 0;
   auto start=begin_;for(unsigned i=0;i<Hop;++i)copy_frame(out,i,start+i);
   stash(start+Hop);primed_=true;pos_q16_=start*65536ull+std::uint64_t(Hop)*rate_;output_+=Hop;return Hop;
  }
  auto nominal=pos_q16_>>16;
  auto lo=nominal>Search?nominal-Search:0;
  lo=std::max(lo,begin_);
  auto hi=nominal+Search;
  if(end_<Grain || end_-Grain<lo)return 0;
  // Full forward search only, unless caller is ending stream.
  hi=std::min(hi,end_-Grain);
  if(!ending_ && hi<nominal+Search)return 0;
  auto best=lo;std::uint64_t best_cost=~std::uint64_t(0);
  auto cost=[&](std::uint64_t start){
   std::uint64_t sum=0;
   // Stereo uses one shared timing offset to preserve phase coherence.
   for(unsigned i=0;i<Overlap;i+=4)for(unsigned c=0;c<2;++c){
    int d=int(tail_[2*i+c])-int(at(start+i,c));sum+=std::uint32_t(d<0?-d:d);}
   // Break near ties in favor of the nominal, avoiding cumulative drift.
   return sum*16u+(start>nominal?start-nominal:nominal-start);
  };
  // Same coarse/refine order and strict less-than tie handling in both paths.
  auto search=[&](auto&& score){
   for(auto pos=lo;pos<=hi;pos+=4){auto c=score(pos);if(c<best_cost){best_cost=c;best=pos;}}
   auto refine_lo=std::max(lo,best>3?best-3:0),refine_hi=std::min(hi,best+3);
   for(auto pos=refine_lo;pos<=refine_hi;++pos){auto c=score(pos);if(c<best_cost){best_cost=c;best=pos;}}
  };
  const auto mode932=v932::revoked?0u:v932::mode;
  // Coarse order may change, but ties must retain the original ascending
  // coarse rank. Refinement retains the original strict-less order.
  auto search932=[&](auto&&score){
   const auto count=static_cast<unsigned>((hi-lo)/4u)+1u;
   const auto predicted=static_cast<std::int64_t>(nominal)+(mode932>=3u?previous_offset932_:0);
   const auto center=std::clamp<std::int64_t>(predicted,static_cast<std::int64_t>(lo),static_cast<std::int64_t>(hi));
   const unsigned pivot=std::min<unsigned>(count-1u,static_cast<unsigned>((static_cast<std::uint64_t>(center)-lo+2u)/4u));
   auto visit=[&](unsigned rank){
    const auto pos=lo+4ull*rank;const bool tie=pos<best;
    const auto c=score(pos,tie);
    if(c<best_cost||(tie&&c==best_cost)){best_cost=c;best=pos;}
   };
   visit(pivot);
   for(unsigned d=1;d<count;++d){if(d<=pivot)visit(pivot-d);if(pivot+d<count)visit(pivot+d);if(d>pivot&&pivot+d>=count)break;}
   const auto refine_lo=std::max(lo,best>3?best-3:0),refine_hi=std::min(hi,best+3);
   for(auto pos=refine_lo;pos<=refine_hi;++pos){auto c=score(pos,false);if(c<best_cost){best_cost=c;best=pos;}}
  };
  const auto started823=v823::clock?v823::clock():0ull;
  if(!v823::mode||v823::revoked){
   if(v823::clock){
    unsigned n=0;search([&](std::uint64_t start){++n;return cost(start);});
    auto& st=v823::stats;++st.grains;st.candidates+=n;
    const auto terms=std::uint64_t(n)*(Overlap/4u)*2u;st.full_terms+=terms;st.actual_terms+=terms;
   }else search(cost);
  }else{
   const bool audit=v823::mode==1u;
   unsigned candidates=0,terms=0,pruned=0,audits=0,failures=0;
   unsigned pairs825=0,audits825=0,failures825=0;
   // 128 term differences <=65535; sum*16+128 <=134215808.
   // All candidates are <=Search from the nominal by the original window.
   // Partial nonnegative SAD plus unchanged distance is a lower bound.
   std::array<unsigned char,64> order932{};
   if(mode932==4u)v932::salience(tail_.data(),order932);
   auto fast_cost=[&]<bool Packed,bool PairAudit>(std::uint64_t start,bool prefer_equal=false)->std::uint64_t{
    ++candidates;
    const auto distance=static_cast<std::uint32_t>(start>nominal?start-nominal:nominal-start);
    const auto bound=static_cast<std::uint32_t>(best_cost>=0xffffffffu?0xffffffffu:best_cost+(prefer_equal?1u:0u));
    std::uint32_t sum=0,result=0;
    unsigned i=0;
    for(;i<Overlap;i+=16){
     for(unsigned j=0;j<16;j+=4){
      const unsigned sequential=i+j;
      const unsigned k=mode932==4u?4u*order932[sequential/4u]:sequential;
      if constexpr(Packed){
       const auto* left=tail_.data()+2*k;
       const auto* right=data_.data()+2*((start+k)%Capacity);
       if constexpr(PairAudit){
        const auto old=sum;sum=v825::packed(left,right,old);
        if((++pairs825&255u)==0u){
         ++audits825;auto expected=v825::scalar(left,right,old);
         if(sum!=expected){++failures825;v825::revoked=true;sum=expected;}
        }
       }else sum=v825::packed(left,right,sum);
      }else{
       const int a=int(tail_[2*k])-int(at(start+k,0));
       const int b=int(tail_[2*k+1])-int(at(start+k,1));
       sum+=static_cast<std::uint32_t>(a<0?-a:a)+static_cast<std::uint32_t>(b<0?-b:b);
      }
     }
     result=sum*16u+distance;
     if(result>=bound&&i+16u<Overlap){++pruned;i+=16u;break;}
    }
    terms+=(i/4u)*2u;
    if(audit){
     ++audits;const auto exact=cost(start);
     const bool partial_wins=result<best_cost||(prefer_equal&&result==best_cost);
     const bool exact_wins=exact<best_cost||(prefer_equal&&exact==best_cost);
     if(partial_wins!=exact_wins||(partial_wins&&result!=exact)){
      ++failures;v823::revoked=true;return exact;
     }
    }
    return result;
   };
   const auto packed_mode=v825::revoked?0u:v825::mode;
   if(mode932&&packed_mode){
    if(packed_mode==1u)search932([&](std::uint64_t start,bool tie){return fast_cost.template operator()<true,true>(start,tie);});
    else search932([&](std::uint64_t start,bool tie){return fast_cost.template operator()<true,false>(start,tie);});
    auto& t=v932::stats;++t.grains;t.pairs+=terms/2u;t.pruned+=pruned;
    if(v932::audit){
      const auto got=best,got_cost=best_cost;best=lo;best_cost=~std::uint64_t(0);
      search(cost);++t.audits;
      if(best!=got||best_cost!=got_cost){++t.failures;v932::revoked=true;}
    }
   }else if(packed_mode==1u)search([&](std::uint64_t start){return fast_cost.template operator()<true,true>(start);});
   else if(packed_mode==2u)search([&](std::uint64_t start){return fast_cost.template operator()<true,false>(start);});
   else search([&](std::uint64_t start){return fast_cost.template operator()<false,false>(start);});
   if(packed_mode){
    auto& x=v825::stats;++x.grains;x.pairs+=terms/2u;x.audits+=audits825;x.failures+=failures825;
   }
   auto& st=v823::stats;++st.grains;st.candidates+=candidates;
   st.full_terms+=std::uint64_t(candidates)*(Overlap/4u)*2u;st.actual_terms+=terms;
   st.pruned+=pruned;st.audits+=audits;st.failures+=failures;
  }
  if(v823::clock){const auto end823=v823::clock();auto&st=v823::stats;
    if(end823>=started823){st.search_ticks+=end823-started823;++st.clock_pairs;}else ++st.clock_bad;
  }
  previous_offset932_=static_cast<int>(static_cast<std::int64_t>(best)-static_cast<std::int64_t>(nominal));
  for(unsigned i=0;i<Overlap;++i){
   for(unsigned c=0;c<2;++c){
    int value=(int(tail_[2*i+c])*int(Overlap-i)+int(at(best+i,c))*int(i))/int(Overlap);
    out[2*i+c]=static_cast<Sample>(value);
   }
  }
  for(unsigned i=Overlap;i<Hop;++i)copy_frame(out,i,best+i);
  stash(best+Hop);
  // Nominal timeline, rather than the selected correlation offset,
  // determines the next grain. Retain enough real input for future search.
  pos_q16_+=std::uint64_t(Hop)*rate_;
  auto next=pos_q16_>>16;
  if(next>Search)begin_=std::max(begin_,std::min(next-Search,end_));
  output_+=Hop;return Hop;
 }
 // End a continuous interval without fabricating samples. Drain available
 // grains, then emit the saved existing overlap once. Any residual input is
 // a real suffix from the nominal analysis position, not silence insertion.
 void end_interval()noexcept{ending_=true;}
 unsigned drain_tail(Sample* out,unsigned limit)noexcept{
  if(!ending_)return 0;
  unsigned n=0;
  if(primed_&&!tail_drained_){
   if(limit<Overlap)return 0;
   std::copy(tail_.begin(),tail_.end(),out);n=Overlap;tail_drained_=true;
   // Grain tail already contains source through the last selected end.
   begin_=std::max(begin_,std::min(tail_source_end_,end_));
  }
  auto count=std::min<std::uint64_t>(limit-n,end_-begin_);
  for(unsigned i=0;i<count;++i)copy_frame(out,n+i,begin_+i);
  begin_+=count;n+=static_cast<unsigned>(count);output_+=n;
  return n;
 }
 bool empty()const noexcept{return begin_==end_&&(!primed_||tail_drained_);}
 void reset()noexcept{begin_=end_=pos_q16_=input_=output_=tail_source_end_=0;primed_=ending_=tail_drained_=false;rate_=65536;previous_offset932_=0;}
 std::uint64_t input_frames()const noexcept{return input_;}
 std::uint64_t output_frames()const noexcept{return output_;}
private:
 Sample at(std::uint64_t frame,unsigned c)const noexcept{return data_[(frame%Capacity)*2+c];}
 void copy_frame(Sample* out,unsigned index,std::uint64_t frame)const noexcept{out[index*2]=at(frame,0);out[index*2+1]=at(frame,1);}
 void stash(std::uint64_t start)noexcept{
  for(unsigned i=0;i<Overlap;++i){tail_[i*2]=at(start+i,0);tail_[i*2+1]=at(start+i,1);}
  tail_source_end_=start+Overlap;
 }
 std::array<Sample,Capacity*2> data_{};
 std::array<Sample,Overlap*2> tail_{};
 std::uint64_t begin_{},end_{},pos_q16_{},input_{},output_{},tail_source_end_{};
 int previous_offset932_{};unsigned rate_{65536};bool primed_{},ending_{},tail_drained_{};
};
}

#else
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <limits>
#include <cstring>
namespace psp::v476 {
namespace v823 {
// Audio worker only; mode set before startup and summary read after join.
inline unsigned mode=0; // 0 baseline, 1 audit, 2 fast
inline bool revoked=false;
inline std::uint64_t(*clock)() noexcept=nullptr;
struct Stats {std::uint64_t grains{},candidates{},full_terms{},actual_terms{},pruned{},audits{},failures{},search_ticks{},clock_pairs{},clock_bad{};};
inline Stats stats{};
}

namespace v825 {
inline unsigned mode=0; // 0 scalar V823, 1 audit, 2 packed
inline bool revoked=false;
struct Stats {std::uint64_t grains{},pairs{},audits{},failures{};};inline Stats stats{};
__attribute__((always_inline)) inline std::uint32_t scalar(const std::int16_t*a,const std::int16_t*b,std::uint32_t sum)noexcept{
 const int x=int(a[0])-int(b[0]),y=int(a[1])-int(b[1]);
 return sum+std::uint32_t(x<0?-x:x)+std::uint32_t(y<0?-y:y);
}
__attribute__((always_inline)) inline std::uint32_t packed(const std::int16_t*a,const std::int16_t*b,std::uint32_t sum)noexcept{
#if defined(__arm__) && !defined(__thumb__) && defined(__ARM_ARCH) && __ARM_ARCH>=6
 std::uint32_t x,y,hi,lo,mag;std::memcpy(&x,a,4);std::memcpy(&y,b,4);
 asm volatile("ssub16 %[mag], %[x], %[y]\n\t"
 "sel %[hi], %[x], %[y]\n\t"
 "sel %[lo], %[y], %[x]\n\t"
 "usub16 %[mag], %[hi], %[lo]\n\t"
 "uxtah %[sum], %[sum], %[mag]\n\t"
 "uxtah %[sum], %[sum], %[mag], ror #16\n\t"
 :[sum]"+&r"(sum),[hi]"=&r"(hi),[lo]"=&r"(lo),[mag]"=&r"(mag)
 :[x]"r"(x),[y]"r"(y):"cc");
 return sum;
#else
 return scalar(a,b,sum);
#endif
}
}
// Streaming stereo overlap-add retimer. Consumes existing PCM only, never
// fills a missing input gap. Fixed-capacity, bounded search, no audio synthesis.
class Stretch {
public:
 static constexpr unsigned Grain=1024,Overlap=256,Hop=Grain-Overlap,Search=128,Capacity=8192;
 using Sample=std::int16_t;
 bool push(const Sample* pcm,unsigned frames) noexcept {
  if(frames>Capacity-(end_-begin_))return false;
  for(unsigned i=0;i<frames;++i){auto j=(end_+i)%Capacity*2;data_[j]=pcm[2*i];data_[j+1]=pcm[2*i+1];}
  end_+=frames;input_+=frames;return true;
 }
 // Rate Q16 is guest logical time divided by wall time. No fast-forward
 // or pitch transposition; only 0.5..1.0 and caller handles intentional gaps.
 void set_rate(unsigned rate_q16)noexcept{rate_=std::clamp(rate_q16,32768u,65536u);}
 unsigned produce(Sample* out,unsigned limit) noexcept {
  if(limit<Hop)return 0;
  if(!primed_){
   if(end_-begin_<Grain)return 0;
   auto start=begin_;for(unsigned i=0;i<Hop;++i)copy_frame(out,i,start+i);
   stash(start+Hop);primed_=true;pos_q16_=start*65536ull+std::uint64_t(Hop)*rate_;output_+=Hop;return Hop;
  }
  auto nominal=pos_q16_>>16;
  auto lo=nominal>Search?nominal-Search:0;
  lo=std::max(lo,begin_);
  auto hi=nominal+Search;
  if(end_<Grain || end_-Grain<lo)return 0;
  // Full forward search only, unless caller is ending stream.
  hi=std::min(hi,end_-Grain);
  if(!ending_ && hi<nominal+Search)return 0;
  auto best=lo;std::uint64_t best_cost=~std::uint64_t(0);
  auto cost=[&](std::uint64_t start){
   std::uint64_t sum=0;
   // Stereo uses one shared timing offset to preserve phase coherence.
   for(unsigned i=0;i<Overlap;i+=4)for(unsigned c=0;c<2;++c){
    int d=int(tail_[2*i+c])-int(at(start+i,c));sum+=std::uint32_t(d<0?-d:d);}
   // Break near ties in favor of the nominal, avoiding cumulative drift.
   return sum*16u+(start>nominal?start-nominal:nominal-start);
  };
  // Same coarse/refine order and strict less-than tie handling in both paths.
  auto search=[&](auto&& score){
   for(auto pos=lo;pos<=hi;pos+=4){auto c=score(pos);if(c<best_cost){best_cost=c;best=pos;}}
   auto refine_lo=std::max(lo,best>3?best-3:0),refine_hi=std::min(hi,best+3);
   for(auto pos=refine_lo;pos<=refine_hi;++pos){auto c=score(pos);if(c<best_cost){best_cost=c;best=pos;}}
  };
  const auto started823=v823::clock?v823::clock():0ull;
  if(!v823::mode||v823::revoked){
   if(v823::clock){
    unsigned n=0;search([&](std::uint64_t start){++n;return cost(start);});
    auto& st=v823::stats;++st.grains;st.candidates+=n;
    const auto terms=std::uint64_t(n)*(Overlap/4u)*2u;st.full_terms+=terms;st.actual_terms+=terms;
   }else search(cost);
  }else{
   const bool audit=v823::mode==1u;
   unsigned candidates=0,terms=0,pruned=0,audits=0,failures=0;
   unsigned pairs825=0,audits825=0,failures825=0;
   // 128 term differences <=65535; sum*16+128 <=134215808.
   // All candidates are <=Search from the nominal by the original window.
   // Partial nonnegative SAD plus unchanged distance is a lower bound.
   auto fast_cost=[&]<bool Packed,bool PairAudit>(std::uint64_t start)->std::uint64_t{
    ++candidates;
    const auto distance=static_cast<std::uint32_t>(start>nominal?start-nominal:nominal-start);
    const auto bound=static_cast<std::uint32_t>(std::min<std::uint64_t>(best_cost,0xffffffffu));
    std::uint32_t sum=0,result=0;
    unsigned i=0;
    for(;i<Overlap;i+=16){
     for(unsigned j=0;j<16;j+=4){
      const unsigned k=i+j;
      if constexpr(Packed){
       const auto* left=tail_.data()+2*k;
       const auto* right=data_.data()+2*((start+k)%Capacity);
       if constexpr(PairAudit){
        const auto old=sum;sum=v825::packed(left,right,old);
        if((++pairs825&255u)==0u){
         ++audits825;auto expected=v825::scalar(left,right,old);
         if(sum!=expected){++failures825;v825::revoked=true;sum=expected;}
        }
       }else sum=v825::packed(left,right,sum);
      }else{
       const int a=int(tail_[2*k])-int(at(start+k,0));
       const int b=int(tail_[2*k+1])-int(at(start+k,1));
       sum+=static_cast<std::uint32_t>(a<0?-a:a)+static_cast<std::uint32_t>(b<0?-b:b);
      }
     }
     result=sum*16u+distance;
     if(result>=bound&&i+16u<Overlap){++pruned;i+=16u;break;}
    }
    terms+=(i/4u)*2u;
    if(audit){
     ++audits;const auto exact=cost(start);
     if((result<best_cost)!=(exact<best_cost)||(result<best_cost&&result!=exact)){
      ++failures;v823::revoked=true;return exact;
     }
    }
    return result;
   };
   const auto packed_mode=v825::revoked?0u:v825::mode;
   if(packed_mode==1u)search([&](std::uint64_t start){return fast_cost.template operator()<true,true>(start);});
   else if(packed_mode==2u)search([&](std::uint64_t start){return fast_cost.template operator()<true,false>(start);});
   else search([&](std::uint64_t start){return fast_cost.template operator()<false,false>(start);});
   if(packed_mode){
    auto& x=v825::stats;++x.grains;x.pairs+=terms/2u;x.audits+=audits825;x.failures+=failures825;
   }
   auto& st=v823::stats;++st.grains;st.candidates+=candidates;
   st.full_terms+=std::uint64_t(candidates)*(Overlap/4u)*2u;st.actual_terms+=terms;
   st.pruned+=pruned;st.audits+=audits;st.failures+=failures;
  }
  if(v823::clock){const auto end823=v823::clock();auto&st=v823::stats;
    if(end823>=started823){st.search_ticks+=end823-started823;++st.clock_pairs;}else ++st.clock_bad;
  }
  for(unsigned i=0;i<Overlap;++i){
   for(unsigned c=0;c<2;++c){
    int value=(int(tail_[2*i+c])*int(Overlap-i)+int(at(best+i,c))*int(i))/int(Overlap);
    out[2*i+c]=static_cast<Sample>(value);
   }
  }
  for(unsigned i=Overlap;i<Hop;++i)copy_frame(out,i,best+i);
  stash(best+Hop);
  // Nominal timeline, rather than the selected correlation offset,
  // determines the next grain. Retain enough real input for future search.
  pos_q16_+=std::uint64_t(Hop)*rate_;
  auto next=pos_q16_>>16;
  if(next>Search)begin_=std::max(begin_,std::min(next-Search,end_));
  output_+=Hop;return Hop;
 }
 // End a continuous interval without fabricating samples. Drain available
 // grains, then emit the saved existing overlap once. Any residual input is
 // a real suffix from the nominal analysis position, not silence insertion.
 void end_interval()noexcept{ending_=true;}
 unsigned drain_tail(Sample* out,unsigned limit)noexcept{
  if(!ending_)return 0;
  unsigned n=0;
  if(primed_&&!tail_drained_){
   if(limit<Overlap)return 0;
   std::copy(tail_.begin(),tail_.end(),out);n=Overlap;tail_drained_=true;
   // Grain tail already contains source through the last selected end.
   begin_=std::max(begin_,std::min(tail_source_end_,end_));
  }
  auto count=std::min<std::uint64_t>(limit-n,end_-begin_);
  for(unsigned i=0;i<count;++i)copy_frame(out,n+i,begin_+i);
  begin_+=count;n+=static_cast<unsigned>(count);output_+=n;
  return n;
 }
 bool empty()const noexcept{return begin_==end_&&(!primed_||tail_drained_);}
 void reset()noexcept{begin_=end_=pos_q16_=input_=output_=tail_source_end_=0;primed_=ending_=tail_drained_=false;rate_=65536;}
 std::uint64_t input_frames()const noexcept{return input_;}
 std::uint64_t output_frames()const noexcept{return output_;}
private:
 Sample at(std::uint64_t frame,unsigned c)const noexcept{return data_[(frame%Capacity)*2+c];}
 void copy_frame(Sample* out,unsigned index,std::uint64_t frame)const noexcept{out[index*2]=at(frame,0);out[index*2+1]=at(frame,1);}
 void stash(std::uint64_t start)noexcept{
  for(unsigned i=0;i<Overlap;++i){tail_[i*2]=at(start+i,0);tail_[i*2+1]=at(start+i,1);}
  tail_source_end_=start+Overlap;
 }
 std::array<Sample,Capacity*2> data_{};
 std::array<Sample,Overlap*2> tail_{};
 std::uint64_t begin_{},end_{},pos_q16_{},input_{},output_{},tail_source_end_{};
 unsigned rate_{65536};bool primed_{},ending_{},tail_drained_{};
};
}

#endif
