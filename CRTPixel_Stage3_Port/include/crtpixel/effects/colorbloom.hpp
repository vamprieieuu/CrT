#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct ColorBloomOptions { double bloom=80,bloomRadius=14,threshold=45,halation=55,edgeGlow=60,rgb=2,chromatic=25,bleed=45,artifacts=50,saturation=35,temperature=-6,tintAmount=35,exposure=45,brightness=18,contrast=35,black=20,softness=50,curvature=0,vignette=25,scan=35,spacing=2.6,thickness=55,maskStrength=15,noise=22,grainSize=1.2,staticNoise=8; std::string blackTint="#1c0f33"; };
Image renderColorBloom(const Image&,const Context&,const ColorBloomOptions&);
double colorBloomMargin(const ColorBloomOptions&,double unit);
}
