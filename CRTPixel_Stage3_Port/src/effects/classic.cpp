#include "crtpixel/effects/classic.hpp"
#include "crtpixel/display.hpp"
#include "crtpixel/pipeline.hpp"
#include <algorithm>
namespace crtpixel::effects {
static void tubeGain(Image&im,const Image&ref){double a=0,b=0;for(size_t i=0;i<im.size();i+=3){if(ref.a[i]<=0)continue;a+=.299*ref.r[i]+.587*ref.g[i]+.114*ref.b[i];b+=.299*im.r[i]+.587*im.g[i]+.114*im.b[i];}double g=b>1e-4?std::min(1.9,std::max(1.0,a/b)):1;if(g!=1)for(size_t i=0;i<im.size();i++){im.r[i]*=(float)g;im.g[i]*=(float)g;im.b[i]*=(float)g;}}
double classicMargin(const ClassicOptions&p,double U){return (p.bloomRadius*15+p.rgb*2+2)*U;}
Image renderClassic(const Image&source,const Context&ctx,const ClassicOptions&p){source.validate();Image src=source;ScreenShapeOptions shape;shape.curvature=p.curvature/100;shape.opaque=ctx.opaque;applyScreenShape(src,ctx,shape);
 Image signal=src;ColorAdjust ca;ca.contrast=(p.contrast/100)*.8;ca.brightness=(p.brightness/100)*.6;ca.black=p.black/100;ca.saturation=p.saturation/100;ca.temperature=p.temperature/50;colorAdjust(signal,ca);
 if(p.bleed>0){CompositeOptions co;co.artifact=(p.bleed/100)*.22;co.bleed=(p.bleed/100)*3;co.shift=(p.bleed/100)*1.1;co.sub=4;applyComposite(signal,ctx,co);}
 applyBeamSoftness(signal,ctx,(p.softness/100)*6,.6);
 if(p.rgb>0){double d=p.rgb*ctx.unit*ctx.scale;signal.r=shiftPlane(signal.r,signal.w,signal.h,-d,0,!ctx.opaque);signal.b=shiftPlane(signal.b,signal.w,signal.h,d,d*.3,!ctx.opaque);}
 Image glowSrc=signal,display=signal;
 if(p.mask!=3){PhosphorOptions po;po.type=p.mask==1?"slot":p.mask==2?"shadow":"aperture";po.size=p.maskSize;po.strength=p.maskStrength/100;applyPhosphorMask(display,ctx,po);}
 ScanlineOptions so;so.spacing=p.spacing;so.thickness=p.thickness/100;so.strength=p.scan/100;applyScanlines(display,ctx,so);
 GrainOptions go;go.amount=p.noise/100;go.size=p.grainSize;go.chroma=.35;go.streak=2.5;go.distribution=3;applyGrain(display,ctx,go);
 applyStaticNoise(display,ctx,p.staticNoise/100);
 applyDiffuse(display,ctx,(p.softness/100)*3.5,.55);
 tubeGain(display,glowSrc);
 Image out=display;
 auto addBloom=[&](double threshold,double radius,double intensity,const std::vector<double>&radii,const std::vector<double>&weights){BloomOptions bo;bo.threshold=threshold;bo.radius=radius;bo.intensity=intensity;bo.radii=radii;bo.weights=weights;auto bright=bloomBright(glowSrc,bo);std::array<std::vector<float>,3> spread;for(int c=0;c<3;c++)spread[c]=bloomSpread(bright[c],out.w,out.h,bo,c);bloomApply(out,spread,bo);};
 if(p.bloom>0)addBloom(.2+(p.threshold/100)*.75,p.bloomRadius*ctx.unit*ctx.scale,ctx.glow*(p.bloom/100)*1.2,{.3,1,2.6},{.5,.35,.25});
 if(p.halation>0)addBloom(.08,p.bloomRadius*ctx.unit*ctx.scale*2.5,ctx.glow*(p.halation/100)*.4,{1,2},{.6,.4});
 ScreenShapeOptions finish;finish.vignette=p.vignette/100;finish.opaque=ctx.opaque;applyScreenShape(out,ctx,finish);spill(out,.35);shoulder(out,.82);return out;
}
}
