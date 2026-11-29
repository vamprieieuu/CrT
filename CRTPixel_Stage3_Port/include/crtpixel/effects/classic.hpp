#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct ClassicOptions { double brightness=6,contrast=12,black=4,softness=45,curvature=0,vignette=30,scan=55,spacing=3.2,thickness=50,maskSize=2.6,maskStrength=35,rgb=.7,bleed=25,saturation=10,temperature=3,bloom=35,bloomRadius=8,threshold=55,halation=25,noise=14,grainSize=1,staticNoise=0; int mask=0; };
Image renderClassic(const Image&,const Context&,const ClassicOptions&);
double classicMargin(const ClassicOptions&,double unit);
}
