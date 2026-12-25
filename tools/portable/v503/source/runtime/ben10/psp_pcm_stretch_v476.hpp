#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <cstddef>
#include <limits>
namespace psp::v476 {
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
  for(auto pos=lo;pos<=hi;pos+=4){auto c=cost(pos);if(c<best_cost){best_cost=c;best=pos;}}
  auto refine_lo=std::max(lo,best>3?best-3:0),refine_hi=std::min(hi,best+3);
  for(auto pos=refine_lo;pos<=refine_hi;++pos){auto c=cost(pos);if(c<best_cost){best_cost=c;best=pos;}}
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
