#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct ChromaOptions {
  double offset=5, angle=0, redShift=100, greenShift=0, blueShift=-100;
  double radial=20, echo=25, defocus=45, bleed=40, fringe=28, shadows=25;
  double fragments=18, fragShift=40, fragSize=35;
  double contrast=12, black=4, brightness=0, saturation=14, scan=16, spacing=3, softness=55;
  double glow=62, glowRadius=13;
};
double chromaMargin(const ChromaOptions&,double unit,double frameW,double frameH);
Image renderChroma(const Image&,const Context&,const ChromaOptions&);
}
