#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct PhosphorDisplayOptions { int pattern=0; double phosphorSize=6,density=55,structure=85,phosphorBright=110,warp=0; std::string phosphorColor="#3ef6e4",glowColor="#12d8ff"; double sourceColor=0,rgb=.6,glow=60,spread=12,threshold=20,hotCore=55,brightness=10,contrast=30,black=12,softness=40,curvature=0,vignette=25,scan=30,spacing=3,thickness=60,variation=25,noise=10; };
Image renderPhosphorDisplay(const Image&,const Context&,const PhosphorDisplayOptions&);
double phosphorDisplayMargin(const PhosphorDisplayOptions&,double unit);
}
