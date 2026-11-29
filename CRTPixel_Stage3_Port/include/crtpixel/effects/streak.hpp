#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct StreakOptions {
 std::string color1="#a86bff",color2="#ff4fd2";
 double streak=70,streakLen=60,threshold=38,balance=0,flare=35,ambient=30;
 double echoes=50,echoSpacing=14,echoRows=45,dotSize=2.4,dotStrength=55,dotColor=55,scan=24;
 double bloom=62,bloomRadius=10,hotCore=35,brightness=0,contrast=10,black=4,saturation=10,softness=55,noise=10;
};
double streakMargin(const StreakOptions&,double unit);
Image renderStreak(const Image&,const Context&,const StreakOptions&);
}
