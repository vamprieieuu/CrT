#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct NeonOptions {
  double edgeWidth=1.6,threshold=18,edgeIntensity=120,detail=50;
  std::string primary="#22d6ff",secondary="#3a48ff";
  double secondaryAmt=35,secondaryOffset=3.5,tubeCore=45,sourceColor=0;
  double interior=16,background=0,structure=55,lineSpacing=2.4,breakup=15;
  double glow=80,glowRadius=11,hotCore=40,contrast=12,black=4,softness=55;
};
double neonMargin(const NeonOptions&,double unit);
Image renderNeon(const Image&,const Context&,const NeonOptions&);
}
