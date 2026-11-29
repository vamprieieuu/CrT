#include "crtpixel/effects/phosphor.hpp"
#include "crtpixel/display.hpp"
#include "crtpixel/effects_common.hpp"
#include <algorithm>
namespace crtpixel::effects {
double phosphorDisplayMargin(const PhosphorDisplayOptions&p,double U){return (p.spread*4+p.rgb*2+2)*U;}
Image renderPhosphorDisplay(const Image&source,const Context&ctx,const PhosphorDisplayOptions&p){source.validate();Image src=source;ScreenShapeOptions shape;shape.curvature=p.curvature/100;shape.opaque=ctx.opaque;applyScreenShape(src,ctx,shape);
 PhosphorSignalOptions po;po.color=p.phosphorColor;po.sourceColor=p.sourceColor;po.black=p.black;po.contrast=p.contrast;po.brightness=p.brightness;po.phosphorBright=p.phosphorBright;auto emitted=phosphorSignal(src,ctx.shapeSignal,po);Image im=std::move(emitted.image);auto signal=std::move(emitted.signal);
 applyBeamSoftness(im,ctx,(p.softness/100)*6,.6);applyUnevenBrightness(im,ctx,p.variation/100);
 LineStructureOptions line;line.spacing=p.phosphorSize;line.density=p.density/100;line.warp=p.warp/100;line.strength=p.structure/100;line.compensate=.35;line.fullFrame=ctx.opaque;
 if(p.pattern==0){line.direction=0;applyLineStructure(im,ctx,line,&signal);}else if(p.pattern==1){line.direction=1;applyLineStructure(im,ctx,line,&signal);}else if(p.pattern==2){line.direction=3;line.contourBlur=3;line.shape=ctx.shapeSignal;applyLineStructure(im,ctx,line,&signal);}else{PhosphorOptions mask;mask.type=p.pattern==4?"slot":p.pattern==5?"shadow":"aperture";mask.size=p.phosphorSize;mask.strength=p.structure/100;mask.compensate=.85;applyPhosphorMask(im,ctx,mask);}
 GrainOptions grain;grain.amount=p.noise/100;grain.size=1;grain.chroma=.2;grain.streak=3;grain.distribution=3;applyGrain(im,ctx,grain);applyDiffuse(im,ctx,(p.softness/100)*3.5,.5);
 Image out=im;ScanlineOptions scan;scan.spacing=p.spacing;scan.thickness=p.thickness/100;scan.strength=p.scan/100;applyScanlines(out,ctx,scan);
 if(p.rgb>0){double d=p.rgb*ctx.unit*ctx.scale;out.r=shiftPlane(out.r,out.w,out.h,-d,0,!ctx.opaque);out.b=shiftPlane(out.b,out.w,out.h,d,0,!ctx.opaque);}
 if(p.glow>0){BloomOptions bo;bo.threshold=(p.threshold/100)*.9;bo.knee=.3;bo.radius=p.spread*ctx.unit*ctx.scale;bo.intensity=ctx.glow*(p.glow/100)*1.1;bo.radii={.4,1.2,3.2};bo.weights={.45,.35,.3};{auto tint=hexToRgb(p.glowColor);bo.tint={tint[0],tint[1],tint[2]};}bo.tintMix=.65;auto bright=bloomBright(im,bo);std::array<std::vector<float>,3> add;for(int c=0;c<3;c++)add[c]=bloomSpread(bright[c],out.w,out.h,bo,c);bloomApply(out,add,bo);}
 spill(out,(p.hotCore/100)*1.3);ScreenShapeOptions finish;finish.vignette=p.vignette/100;finish.opaque=ctx.opaque;applyScreenShape(out,ctx,finish);shoulder(out,.85);return out;
}
}
