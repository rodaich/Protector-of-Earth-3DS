#include "psp_touch_omnitrix_v788.hpp"
#include <cassert>
#include <iostream>
using psp::v788::TouchOmnitrix;
int main(){
 TouchOmnitrix t;
 assert(t.sample(10,true,true,160,88)==TouchOmnitrix::R);
 assert(t.sample(10,true,true,160,88)==TouchOmnitrix::R);
 assert(t.sample(11,true,true,160,88)==TouchOmnitrix::R);
 assert(t.sample(12,true,false,0,0)==TouchOmnitrix::R);
 assert(t.sample(13,true,false,0,0)==0);
 assert(t.sample(14,true,true,48,88)==TouchOmnitrix::Left);
 assert(t.sample(17,true,true,48,88)==0);
 assert(t.sample(18,true,true,270,88)==0);
 assert(t.sample(19,true,false,0,0)==0);
 assert(t.sample(20,true,true,270,88)==TouchOmnitrix::Right);
 assert(t.sample(21,false,true,270,88)==0);
 assert(t.sample(22,true,true,160,88)==0); // no false activation on UI change
 assert(t.sample(23,true,false,0,0)==0);
 assert(t.sample(24,true,true,160,210)==0); // bars are not controls
 assert(t.sample(1,true,true,160,88)==0); // reset/rewind cannot emit stale pulse
 assert(t.sample(2,true,false,0,0)==0);
 assert(t.sample(3,true,true,160,88)==TouchOmnitrix::R);
 for(int y=-1;y<=240;++y)for(int x=-1;x<=320;++x){auto b=TouchOmnitrix::zone(x,y);assert(b==0||b==TouchOmnitrix::R||b==TouchOmnitrix::Left||b==TouchOmnitrix::Right);}
 std::cout<<"PASS: native touch hitboxes, original PSP masks, 3-VBlank pulses, held/deactivation/rewind safety\n";
}
