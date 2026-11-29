#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct ContourOptions {
 std::string phosphorColor="#d6f2ff",glowColor="#6fd2ff";
 double spacing=10,lineWidth=42,spacingVar=30,tonal=35,threshold=40,outer=40,breaks=0,inner=45;
 double wave=25,waveLen=26,waveBands=55,sourceColor=0,phosphorBright=145,fill=6,variation=25;
 double glow=68,glowSpread=10,hotCore=50,contrast=12,black=5,brightness=0,softness=55;
};
double contourMargin(const ContourOptions&,double unit);
Image renderContour(const Image&,const Context&,const ContourOptions&);
}
