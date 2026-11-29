#include "crtpixel/effects/reference.hpp"
#include "crtpixel/effects_common.hpp"
#include "crtpixel/display.hpp"
#include "crtpixel/signal.hpp"
#include "crtpixel/overlays.hpp"
#include "crtpixel/structures.hpp"
#include <algorithm>
#include <cmath>

namespace crtpixel::effects {
namespace {
using Stops=std::vector<std::array<double,4>>;
const Stops rgb{{0,0.01,0.01,0.025},{.2,.05,.12,.5},{.48,.02,.7,1},{.72,.25,.85,1},{1,1,.98,1}};
const Stops cyan{{0,0,.01,.025},{.22,0,.08,.2},{.5,0,.65,.8},{.78,.12,.9,1},{1,.75,1,1}};
const Stops amber{{0,.025,.005,0},{.25,.22,.045,.005},{.55,.9,.32,.025},{.82,1,.68,.16},{1,1,.95,.7}};
const Stops digital{{0,0,.005,.02},{.25,0,.04,.16},{.52,0,.55,.78},{.8,.1,.9,1},{1,.8,1,1}};
std::vector<float> lut(const Stops&s){return paletteLut(s);}
void addBloom(Image&im,const Context&ctx,const ReferenceOptions&p,double tintMix=0,std::array<double,3> tint={1,1,1}){
 if(p.halation<=0&&p.glow<=0) return;
 BloomOptions b;b.threshold=std::clamp(p.threshold/100.0,.02,.95);b.knee=.3;b.radius=std::max(.5,p.spread*ctx.unit*ctx.scale*2.2);b.intensity=ctx.glow*(std::max(p.halation,p.glow)*.01)*.5;b.tint=tint;b.tintMix=tintMix;b.radii={.45,1.2,2.8};b.weights={.45,.35,.25};b.channelSpread={1.2,1,1.15};Image glow=im;bloom(im,glow,b);
}
void palette(Image&im,const Context&ctx,const ReferenceOptions&p,const Stops&s){PhosphorSignalOptions so;so.sourceColor=p.sourceColor;so.black=p.black;so.contrast=p.contrast;so.brightness=p.brightness;so.phosphorBright=p.phosphorBright;auto q=paletteSignal(im,ctx.shapeSignal,ctx.ink,so,p.hue,lut(s));im=std::move(q.image);}
void finishDisplay(Image&im,const Context&ctx,const ReferenceOptions&p,double scanScale=1){applyTone(im,p.contrast/100,p.brightness/100,p.black/100,0);ScanlineOptions sl;sl.spacing=std::max(1.2,p.scanSpacing*scanScale);sl.strength=p.scan/100;applyScanlines(im,ctx,sl);applyDiffuse(im,ctx,p.softness/100*2.5,.45);}
}
double referenceMargin(ReferenceLook look,const ReferenceOptions&p,const Context&ctx){double u=ctx.unit;switch(look){case ReferenceLook::RgbStrands:return (p.spread*10+p.rgb*2+4)*u;case ReferenceLook::RgbGlow:return (p.spread*10+4)*u;case ReferenceLook::CyanDots:case ReferenceLook::CyanContour:return (p.spread*4+4)*u;case ReferenceLook::AmberLines:case ReferenceLook::AmberRibbons:return (p.spread*5+p.echoSpacing*p.echoCount+4)*u;case ReferenceLook::SignalScan:case ReferenceLook::SignalBreak:{SignalOptions o;o.intensity=p.intensity/100;o.displace=p.displace/100;o.tearFreq=p.tearFreq/100;o.interrupt=p.interrupt/100;o.echo=p.echo/100;o.rgb=p.rgb/100;return signalReach(o,(int)std::max(1.0,ctx.frameW),u)+(p.spread*4+4)*u;}}return 0;}
Image renderReference(ReferenceLook look,const Image&source,const Context&ctx,const ReferenceOptions&p){source.validate();Image im=source;const bool cyanLook=look==ReferenceLook::CyanDots||look==ReferenceLook::CyanContour||look==ReferenceLook::SignalScan||look==ReferenceLook::SignalBreak;const bool amberLook=look==ReferenceLook::AmberLines||look==ReferenceLook::AmberRibbons;palette(im,ctx,p,amberLook?amber:(cyanLook?((look==ReferenceLook::SignalScan||look==ReferenceLook::SignalBreak)?digital:cyan):rgb));
 const auto signal=imageSignal(im);const double U=ctx.unit;
 switch(look){
 case ReferenceLook::RgbStrands:{if(p.edgeGlow>0){auto L=luma(im);auto bl=blur(L,im.w,im.h,3*U*ctx.scale,3*U*ctx.scale);double k=p.edgeGlow/100*1.8;for(size_t i=0;i<im.size();i++){double e=std::max(0.0,(double)L[i]-bl[i])*k;im.r[i]+=im.r[i]*e;im.g[i]+=im.g[i]*e;im.b[i]+=im.b[i]*e;}}LineStructureOptions ls;ls.direction=1;ls.spacing=p.strandSpacing;ls.density=.5;ls.warp=6;ls.strength=p.strands/100*.85;ls.compensate=.5;applyLineStructure(im,ctx,ls,&signal);PhosphorOptions pm;pm.type="aperture";pm.size=p.maskSize;pm.strength=p.maskStrength/100;pm.compensate=.8;applyPhosphorMask(im,ctx,pm);CompositeOptions co;co.artifact=0;co.bleed=p.bleed/100*3;co.shift=p.bleed/100;applyComposite(im,ctx,co);break;}
 case ReferenceLook::RgbGlow:{applyUnevenBrightness(im,ctx,p.variation/100);applyDiffuse(im,ctx,1+p.diffusion/100*5,.35+p.diffusion/100*.35);PhosphorOptions pm;pm.type="shadow";pm.size=p.maskSize;pm.strength=p.maskStrength/100;pm.compensate=.9;applyPhosphorMask(im,ctx,pm);if(p.edgeGlow>0){auto L=luma(im),bl=blur(L,im.w,im.h,4*U*ctx.scale,4*U*ctx.scale);for(size_t i=0;i<im.size();i++){double e=std::max(0.0,(double)L[i]-bl[i])*p.edgeGlow/100*1.6;im.r[i]+=e*.9;im.g[i]+=e;im.b[i]+=e*1.1;}}break;}
 case ReferenceLook::CyanDots:{applyUnevenBrightness(im,ctx,p.variation/100);LineStructureOptions ls;ls.direction=0;ls.spacing=p.pitch;ls.density=p.dotSize/100;ls.warp=p.waveWarp/100*5;ls.strength=p.structure/100;ls.compensate=.45;applyLineStructure(im,ctx,ls,&signal);ls.direction=1;ls.warp=p.waveWarp/100*1.4;applyLineStructure(im,ctx,ls,&signal);applyDiffuse(im,ctx,p.softness/100*2.5,.45);break;}
 case ReferenceLook::CyanContour:{LineStructureOptions ls;ls.direction=0;ls.spacing=p.spacing;ls.density=p.density/100;ls.warp=p.lineWarp/100*5;ls.strength=p.structure/100;ls.levels=12;ls.shape=ctx.shapeSignal;applyLineStructure(im,ctx,ls,&signal);ls.direction=1;ls.warp*=.45;ls.strength*=.65;applyLineStructure(im,ctx,ls,&signal);applyDiffuse(im,ctx,p.softness/100*2.5,.45);break;}
 case ReferenceLook::AmberLines:{LineStructureOptions ls;ls.direction=0;ls.spacing=p.spacing;ls.density=p.density/100;ls.warp=p.lineWarp/100*4;ls.strength=p.structure/100;ls.compensate=.35;applyLineStructure(im,ctx,ls,&signal);ls.direction=1;ls.spacing*=1.5;ls.warp=p.interference/100*3;ls.strength=p.beat/100*.6;applyLineStructure(im,ctx,ls,&signal);break;}
 case ReferenceLook::AmberRibbons:{LineStructureOptions ls;ls.direction=0;ls.spacing=p.spacing;ls.density=p.density/100;ls.warp=p.lineWarp/100*4;ls.strength=p.structure/100;ls.compensate=.35;applyLineStructure(im,ctx,ls,&signal);Image base=im;int count=std::clamp((int)std::lround(p.echoCount),0,8);for(int j=1;j<=count&&p.echo>0;j++){double dx=-p.echoSpacing*U*ctx.scale*j,dy=dx*(-p.ribbonDrop/100*.6),weight=p.echo/100*.65*std::pow(p.echoDecay/100,j-1);Image echo=base;echo.r=shiftPlane(base.r,im.w,im.h,dx,dy,!ctx.opaque);echo.g=shiftPlane(base.g,im.w,im.h,dx,dy,!ctx.opaque);echo.b=shiftPlane(base.b,im.w,im.h,dx,dy,!ctx.opaque);for(size_t i=0;i<im.size();i++){im.r[i]+=echo.r[i]*weight;im.g[i]+=echo.g[i]*weight;im.b[i]+=echo.b[i]*weight;}}break;}
 case ReferenceLook::SignalScan:case ReferenceLook::SignalBreak:{SignalOptions so;so.intensity=p.intensity/100;so.displace=p.displace/100;so.tearAmount=look==ReferenceLook::SignalScan?.3:.45;so.tearFreq=p.tearFreq/100;so.fragSize=look==ReferenceLook::SignalScan?.15:.25;so.stretch=look==ReferenceLook::SignalBreak?.2:0;so.duplicate=look==ReferenceLook::SignalBreak?.2:.1;so.interrupt=p.interrupt/100;so.echo=p.echo/100;so.jitter=look==ReferenceLook::SignalBreak?.25:.1;so.rgb=p.rgb/100;so.variation=.6;so.opaque=ctx.opaque;auto field=buildSignalField(ctx,im.w,im.h,so);im=warpSignal(im,ctx,field,so);applySignalDropouts(im,ctx,field);if(look==ReferenceLook::SignalBreak&&p.echo>0)im=applySignalEchoes(im,ctx,field,2,10*U*ctx.scale,.6,-1);double noise=p.bands/100*.35;applyStaticNoise(im,ctx,noise,nullptr,false);applyStaticNoise(im,ctx,(look==ReferenceLook::SignalBreak?.7:.6)*p.intensity/100,nullptr,true);break;}
 }
 finishDisplay(im,ctx,p,(look==ReferenceLook::CyanDots||look==ReferenceLook::CyanContour)?1.0:.5);addBloom(im,ctx,p,amberLook?.55:0,amberLook?std::array<double,3>{1,.5,.12}:std::array<double,3>{1,1,1});return im;
}
}
