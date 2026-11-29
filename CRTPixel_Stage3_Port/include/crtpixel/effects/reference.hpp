#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
enum class ReferenceLook { RgbStrands, RgbGlow, CyanDots, CyanContour, AmberLines, AmberRibbons, SignalScan, SignalBreak };
struct ReferenceOptions {
  double maskSize=2.4, maskStrength=70, edgeGlow=70, strands=60, strandSpacing=4.5, rgb=0.9, bleed=25;
  double variation=30, diffusion=60, pitch=7, dotSize=52, waveWarp=60, structure=90;
  double spacing=3.6, density=55, lineWarp=55, interference=66, beat=14, echo=18, echoCount=3, echoSpacing=16, ribbonDrop=45, echoDecay=65;
  double intensity=15, displace=35, tearFreq=15, interrupt=10, bands=50, hud=55, hudSize=26, prism=40;
  double sourceColor=10, phosphorBright=160, hue=0, contrast=25, black=6, brightness=15, softness=35, scan=30, scanSpacing=3;
  double glow=60, spread=9, threshold=18, halation=25;
  int seed=1;
};
double referenceMargin(ReferenceLook,const ReferenceOptions&,const Context&);
Image renderReference(ReferenceLook,const Image&,const Context&,const ReferenceOptions&);
}
