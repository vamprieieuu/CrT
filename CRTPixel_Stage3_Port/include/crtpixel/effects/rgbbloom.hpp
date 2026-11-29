#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct RgbBloomOptions { std::string displayMode="dark"; double pitch=8,dotSize=80,response=60,density=85,clusters=70,clusterSize=8,saturation=30,fringe=35,fringeWidth=3,glints=35,glintLen=9,glintThr=45,bloom=78,bloomSat=60,bloomRadius=10,brightness=10,contrast=14,black=3,softness=50; };
double rgbBloomMargin(const RgbBloomOptions&,double unit);
Image renderRgbBloom(const Image&,const Context&,const RgbBloomOptions&);
}
