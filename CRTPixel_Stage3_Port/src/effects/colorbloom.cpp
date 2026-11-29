#include "crtpixel/effects/colorbloom.hpp"
#include "crtpixel/display.hpp"
#include <algorithm>
namespace crtpixel::effects {
double colorBloomMargin(const ColorBloomOptions&p,double U){return (p.bloomRadius*13.5+p.rgb*2+2)*U;}
Image renderColorBloom(const Image&source,const Context&ctx,const ColorBloomOptions&p){source.validate();Image src=source;ScreenShapeOptions shape;shape.curvature=p.curvature/100;shape.opaque=ctx.opaque;applyScreenShape(src,ctx,shape);Image signal=src;
 if(p.edgeGlow>0){double amt=p.edgeGlow/100*1.8;for(auto*plane:{&signal.r,&signal.g,&signal.b}){auto bl=blur(*plane,signal.w,signal.h,4*ctx.unit*ctx.scale,4*ctx.unit*ctx.scale);for(size_t i=0;i<plane->size();i++)(*plane)[i]=std::max(0.f,(*plane)[i]+(float)(amt*((*plane)[i]-bl[i])));}}
 ColorAdjust ca;ca.contrast=(p.contrast/100)*.9;ca.brightness=(p.brightness/100)*.7;ca.black=(p.black/100)*.8;ca.saturation=(p.saturation/100)*1.2;ca.temperature=p.temperature/50;ca.pivot=.38;ca.gain=1+(p.exposure/100)*1.5*(ctx.ink?.25:1);colorAdjust(signal,ca);
 if(p.artifacts>0||p.bleed>0){CompositeOptions co;co.artifact=p.artifacts/100*1.8;co.bleed=p.bleed/100*5;co.shift=p.bleed/100*2;co.sub=8;applyComposite(signal,ctx,co);}
 applyBeamSoftness(signal,ctx,p.softness/100*6,.7);if(p.rgb>0){double d=p.rgb*ctx.unit*ctx.scale;signal.r=shiftPlane(signal.r,signal.w,signal.h,-d,0,!ctx.opaque);signal.b=shiftPlane(signal.b,signal.w,signal.h,d,0,!ctx.opaque);}if(p.chromatic>0){double k=p.chromatic/100*.012;signal.r=scalePlane(signal.r,signal.w,signal.h,k,!ctx.opaque);signal.b=scalePlane(signal.b,signal.w,signal.h,-k,!ctx.opaque);}
 Image glowSrc=signal,display=signal;PhosphorOptions mask;mask.type="aperture";mask.size=2.2;mask.strength=p.maskStrength/100;applyPhosphorMask(display,ctx,mask);ScanlineOptions scan;scan.spacing=p.spacing;scan.thickness=p.thickness/100;scan.strength=p.scan/100;applyScanlines(display,ctx,scan);
 GrainOptions grain;grain.amount=p.noise/100;grain.size=p.grainSize;grain.chroma=.6;grain.streak=3;grain.distribution=1;applyGrain(display,ctx,grain);applyStaticNoise(display,ctx,p.staticNoise/100,nullptr,true);applyDiffuse(display,ctx,p.softness/100*3.5,.6);Image out=display;
 auto bloomPass=[&](double threshold,double radius,double intensity,const std::vector<double>&radii,const std::vector<double>&weights,const std::array<double,3>&spread){BloomOptions bo;bo.threshold=threshold;bo.knee=.3;bo.radius=radius;bo.intensity=intensity;bo.radii=radii;bo.weights=weights;bo.channelSpread=spread;auto bright=bloomBright(glowSrc,bo);std::array<std::vector<float>,3> add;for(int c=0;c<3;c++)add[c]=bloomSpread(bright[c],out.w,out.h,bo,c);bloomApply(out,add,bo);};
 if(p.bloom>0) bloomPass(.15+(p.threshold/100)*.8,p.bloomRadius*ctx.unit*ctx.scale,ctx.glow*(p.bloom/100)*1.6,{.3,1,2.6},{.5,.35,.25},{1.35,1,.8});
 if(p.halation>0) bloomPass(.3,p.bloomRadius*ctx.unit*ctx.scale*2.5,ctx.glow*(p.halation/100)*.65,{1,1.8},{.6,.4},{1,1,1});
 if(p.tintAmount>0){auto t=hexToRgb(p.blackTint);double k=p.tintAmount/100*.9;for(size_t i=0;i<out.size();i++){double a=out.a[i];if(a<=0)continue;double l=std::min(1.0,std::max({out.r[i],out.g[i],out.b[i]})/a),d=(1-l)*(1-l)*k*a;out.r[i]+=(float)(t[0]*d);out.g[i]+=(float)(t[1]*d);out.b[i]+=(float)(t[2]*d);}}
 ScreenShapeOptions finish;finish.vignette=p.vignette/100;finish.opaque=ctx.opaque;applyScreenShape(out,ctx,finish);spill(out,.22);shoulder(out,.8);return out;
}
}
