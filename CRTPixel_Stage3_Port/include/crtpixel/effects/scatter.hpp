#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct ScatterOptions {
  std::string phosphorColor="#f4ead4",glowColor="#aebdff";
  double phosphorBright=165,base=5,contour=85,spacing=6.5,range=62;
  double scatter=72,pointSize=1.3,clusters=50,shadowPts=30;
  double frag=30,zigzag=25,vLines=30,hLines=25;
  double glow=72,glowSpread=9,contrast=18,black=6,brightness=0,softness=50;
};
double scatterMargin(const ScatterOptions&,double unit);
Image renderScatter(const Image&,const Context&,const ScatterOptions&);
}
