#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
enum class BloomLook { Prism, Electric, Arcade, Thermal, Acid, Sunset, SpectralEdge, Halftone, BeamTrails, Dither };
struct BloomFamilyOptions { double bloom=70,bloomRadius=12,threshold=35,halation=45,edgeGlow=45,exposure=25,brightness=10,contrast=35,black=18,saturation=0,vignette=20,hue=0,sourceColor=0,phosphorBright=100,rgb=0,bleed=0,tintAmount=25,chromatic=0,artifacts=0,softness=6,scan=85,spacing=2.6,noise=18,grainSize=1.2,prism=70,rim=75,interior=55,maskSize=3,maskStrength=85,drift=35,driftFreq=30,smear=55,ring=60,edge=80,edgeWidth=1.6,hueTurn=0,pitch=9,dotSize=100,dotGlow=45,trail=45,trailAmt=70,trailThreshold=40,cell=3.2; int seed=1; };
double bloomFamilyMargin(BloomLook,const BloomFamilyOptions&,const Context&);
Image renderBloomFamily(BloomLook,const Image&,const Context&,const BloomFamilyOptions&);
}
