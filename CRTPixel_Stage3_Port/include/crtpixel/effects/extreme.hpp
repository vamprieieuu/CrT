#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct ExtremeOptions { double intensity=38,displace=40,wave=30,waveFreq=3,vDisplace=10,stretch=45,tearAmount=40,tearFreq=35,fragSize=45,variation=60,echo=30,echoCount=3,echoSpacing=14,echoDecay=70,position=50,spread=50,lineSpacing=7,density=50,lineWarp=25,phosphorBright=115,sourceColor=0,rgb=60,glow=70,glowSpread=14,hotCore=60,contrast=30,black=12,scan=40,spacing=3,softness=40,vignette=20,noise=10,staticNoise=10; int direction=0,region=0,lineStructure=0; std::string phosphorColor="#2ff3ff",glowColor="#00e1ff"; };
Image renderExtreme(const Image&,const Context&,const ExtremeOptions&);
double extremeMargin(const ExtremeOptions&,double frameWidth,double unit);
}
