#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct InterferenceOptions { double intensity=45,displace=50,tearAmount=35,tearFreq=40,fragSize=35,stretch=25,duplicate=25,interrupt=20,jitter=30,variation=55,wave=12,waveFreq=6,vDisplace=0,position=50,spread=45,rgb=45,saturation=0,contrast=8,black=3,scan=25,spacing=3,softness=35,staticNoise=25,noise=10; int direction=0,region=2; };
Image renderInterference(const Image&,const Context&,const InterferenceOptions&);
double interferenceMargin(const InterferenceOptions&,double frameWidth,double unit);
}
