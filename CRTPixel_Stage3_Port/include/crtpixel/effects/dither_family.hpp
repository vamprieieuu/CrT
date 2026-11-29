#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
enum class DitherLook { Triad,SubpixelScatter,ArcadeBayer,Bloom,Ember,NeonHaze,SpectralBayer,EdgeSpark,ChromaNoise,Contour,Ripple,Topo,Scanline,Snow,Interlace,Lcd,Hex,OneBit,Stipple,Aurora };
struct DitherOptions { double cell=2.2,amount=65,secondary=50,tertiary=50,mask=35,bloom=65,bloomRadius=10,threshold=30,halation=40,edgeGlow=35,scan=25,spacing=2.4,noise=8,grainSize=1,sourceColor=0,phosphorBright=100,brightness=120,contrast=30,black=12,saturation=0,exposure=10,rgb=0,chromatic=0,bleed=0,artifacts=0,softness=6,tintAmount=25,vignette=0; double stripe=75,gap=10,contrastD=60,hue=0,field=45,dotSize=100,angle=0; int steps=6,levels=4,paletteSteps=6,seed=1; double wobble=0.4,flow=1.4,layerScale=170,wave=50; double scatter=70,haze=50,solid=70,offset=2,spectral=85,edge=85,interior=25,edgeWidth=1.4,chromaOff=50,smooth=6,ripple=60,bands=3,contours=30,dash=2.5,jitter=35,bandsAmt=50,roll=40,cellFill=72,bias=0; };
double ditherFamilyMargin(DitherLook,const DitherOptions&,const Context&);
Image renderDitherFamily(DitherLook,const Image&,const Context&,const DitherOptions&);
}
