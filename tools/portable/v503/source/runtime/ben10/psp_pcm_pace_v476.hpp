#pragma once
#include <cstdint>
#include <algorithm>
namespace psp::v476 {
struct Pace {
 struct Result {unsigned rate{65536};bool continuous{false};bool reset{false};};
 std::uint64_t last_guest{},last_wall{},window_us{},window_frames{};
 unsigned last_frames{},rate{65536};
 bool seen{};
 Result observe(std::uint64_t guest_us,std::uint64_t wall_us,unsigned frames)noexcept{
  Result result{};
  if(!seen){seen=true;last_guest=guest_us;last_wall=wall_us;last_frames=frames;return result;}
  const auto expected=last_guest+std::uint64_t(last_frames)*1000000u/44100u;
  const bool continuous=guest_us+2000u>=expected && guest_us<=expected+2000u && wall_us>last_wall && wall_us-last_wall<=300000u;
  if(!continuous){window_us=window_frames=0;rate=65536;result.reset=true;}
  else{
   window_us+=wall_us-last_wall;window_frames+=last_frames;
   if(window_us>=100000u){
    auto target=static_cast<unsigned>(std::clamp<std::uint64_t>(window_frames*65536ull*1000000ull/(window_us*44100ull),32768,65536));
    // Fast enough to follow sustained low FPS, slow enough to ignore one packet.
    rate=(rate*3+target)/4;window_us=window_frames=0;
   }
  }
  last_guest=guest_us;last_wall=wall_us;last_frames=frames;
  result.rate=rate;result.continuous=continuous;return result;
 }
};
}
