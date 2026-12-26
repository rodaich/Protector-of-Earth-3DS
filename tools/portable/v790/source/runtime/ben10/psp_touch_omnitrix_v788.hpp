#pragma once
#include <cstdint>
namespace psp::v788 {
// Native bottom-screen touch maps to original PSP pad buttons. It never
// changes health, XP, transformation state or any guest memory.
struct TouchOmnitrix{
 static constexpr std::uint32_t Left=0x80u,Right=0x20u,R=0x200u;
 static constexpr std::uint64_t HoldVblanks=3;
 bool was_down=false;std::uint64_t last_frame=0,until=0;std::uint32_t pulse=0;
 static constexpr std::uint32_t zone(int x,int y)noexcept{
  if(x<0||x>=320||y<0||y>=240)return 0;
  // Arrows and center are actual touch hitboxes (bottom native pixels).
  if(y>=42&&y<=134&&x>=16&&x<=84)return Left;
  if(y>=42&&y<=134&&x>=236&&x<=304)return Right;
  const int dx=x-160,dy=y-88;
  if(dx*dx+dy*dy<=58*58)return R;
  return 0;
 }
 std::uint32_t sample(std::uint64_t frame,bool active,bool down,int x,int y)noexcept{
  if(frame<last_frame){was_down=down;pulse=0;until=0;}
  last_frame=frame;
  if(!active){was_down=down;pulse=0;until=0;return 0;}
  if(down&&!was_down){pulse=zone(x,y);until=frame+HoldVblanks;}
  was_down=down;
  if(frame>=until)pulse=0;
  return pulse;
 }
};
}
