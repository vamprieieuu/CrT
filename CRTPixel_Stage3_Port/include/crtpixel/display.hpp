#pragma once
#include "core.hpp"
namespace crtpixel {
struct ScanlineOptions { double spacing=3,thickness=.5,strength=0,compensate=.5; };
struct PhosphorOptions { std::string type="aperture"; double size=2,strength=0,compensate=.6; bool fullFrame=false; };
void applyScanlines(Image& image,const Context& context,const ScanlineOptions& options);
void applyPhosphorMask(Image& image,const Context& context,const PhosphorOptions& options);
void applyBeamSoftness(Image& image,const Context& context,double amount,double verticalRatio=0.25);
struct CompositeOptions { double artifact=0,bleed=0,shift=0,sub=5; };
struct LineStructureOptions { double strength=0,spacing=3,density=.5,warp=0,levels=9,compensate=.7,contourBlur=3; int direction=0; bool shape=false,fullFrame=false; };
void applyComposite(Image&,const Context&,const CompositeOptions&);
void applyLineStructure(Image&,const Context&,const LineStructureOptions&,const std::vector<float>* signal=nullptr);
void applyDiffuse(Image& image,const Context& context,double amount,double mix);
struct GrainOptions { double amount=0,size=1,chroma=0,streak=2.5,color=0; int distribution=0; std::array<double,3> tint{0,0,0}; bool useTint=false; };
struct ScreenShapeOptions { double curvature=0,vignette=0; bool opaque=false; };
void applyGrain(Image&,const Context&,const GrainOptions&);
void applyRgbGrain(Image&,const Context&,const GrainOptions&);
void applyStaticNoise(Image&,const Context&,double amount,const std::vector<float>* rowWeight=nullptr,bool colorful=false);
void applyUnevenBrightness(Image&,const Context&,double amount);
void applyScreenShape(Image&,const Context&,const ScreenShapeOptions&);
}
