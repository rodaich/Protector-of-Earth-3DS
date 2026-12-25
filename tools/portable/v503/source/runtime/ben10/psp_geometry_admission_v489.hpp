#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <cstddef>
namespace psp::v489 {
// Admission is a prediction ONLY. A collision can admit a cold model or
// bypass a hot one; it cannot make a cache result match. The actual V57
// resident-cache key and full exact comparison remain unchanged.
enum class Mode:unsigned{Off,Force,Adaptive};
inline Mode mode=Mode::Off;
class Pressure {
 unsigned score_{};bool active_{};
 std::uint64_t prior_candidates_{},prior_nonhits_{},prior_blocked_{};
public:
 std::uint64_t active_submissions{},transitions{};
 void begin(std::uint64_t candidates,std::uint64_t nonhits,std::uint64_t blocked)noexcept{
  const auto c=candidates-prior_candidates_,m=nonhits-prior_nonhits_,b=blocked-prior_blocked_;
  prior_candidates_=candidates;prior_nonhits_=nonhits;prior_blocked_=blocked;
  if(c>=32){
   const bool high=m*2u>=c&&(b*20u>=c||active_);
   if(high)score_=score_>=6u?8u:score_+2u;
   else if(score_)--score_;
   const bool next=active_?score_!=0u:score_>=4u;
   if(next!=active_){active_=next;++transitions;}
  }
  if(active_)++active_submissions;
 }
 bool active()const noexcept{return active_;}
};
struct Counters{std::uint64_t queries{},admitted{},bypassed{};};
class Admission{
 struct Entry{std::uint32_t key{},fingerprint{},epoch{};bool seen{};};
 std::array<Entry,1024> table_{};
 std::uint32_t epoch_{};
 Counters counters_{};
 static std::uint32_t mix(std::uint32_t h,std::uint32_t x)noexcept{
   h^=x+0x9e3779b9u+(h<<6)+(h>>2);return h;
 }
 static std::uint32_t sample(const std::uint8_t* raw,unsigned size)noexcept{
   if(size<4u){std::uint32_t x=0;std::memcpy(&x,raw,size);return x;}
   const unsigned last=size-4u;std::uint32_t h=0x811c9dc5u;
   for(unsigned at:{0u,last/4u,last/2u,last-last/4u,last}){
      std::uint32_t x;std::memcpy(&x,raw+at,4u);h=mix(h,x);
   }
   return h;
 }
public:
 void begin_submission()noexcept{++epoch_;}
 template<class Key>
 bool admit(const Key& k,const std::uint8_t* bytes)noexcept{
   ++counters_.queries;
   if(!bytes||!k.size){++counters_.bypassed;return false;}
   auto key=mix(mix(mix(mix(k.address,k.vtype),k.count),k.material),k.size);
   auto hash=sample(bytes,k.size);
   auto& e=table_[(key^(key>>16))&1023u];
   const bool yes=e.seen&&e.key==key&&e.fingerprint==hash&&epoch_-e.epoch<=2u;
   e={key,hash,epoch_,true};
   if(yes)++counters_.admitted;else ++counters_.bypassed;
   return yes;
 }
 const Counters& stats()const noexcept{return counters_;}
};
}
