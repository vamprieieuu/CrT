#include "crtpixel/effects/extreme.hpp"
#include "crtpixel/display.hpp"
#include "crtpixel/effects_common.hpp"
#include "crtpixel/signal.hpp"
namespace crtpixel::effects {
static SignalOptions extremeSignal(const ExtremeOptions&p){SignalOptions o;o.intensity=p.intensity/100;o.displace=p.displace/100;o.wave=p.wave/100;o.waveFreq=p.waveFreq;o.vDisplace=p.vDisplace/100;o.stretch=p.stretch/100;o.tearAmount=p.tearAmount/100;o.tearFreq=p.tearFreq/100;o.fragSize=p.fragSize/100;o.variation=p.variation/100;o.echo=p.echo/100;o.position=p.position/100;o.spread=p.spread/100;o.direction=p.direction;o.region=p.region;o.echoAll=true;o.jitter=.25;return o;}
double extremeMargin(const ExtremeOptions&p,double fw,double U){auto o=extremeSignal(p);o.echo=p.echo/100;return signalReach(o,(int)fw,U)+p.echoCount*p.echoSpacing*U*.5+p.glowSpread*3*U;}
Image renderExtreme(const Image&source,const Context&ctx,const ExtremeOptions&p){source.validate();PhosphorSignalOptions ps;ps.color=p.phosphorColor;ps.sourceColor=p.sourceColor;ps.black=p.black;ps.contrast=p.contrast;ps.brightness=0;ps.phosphorBright=p.phosphorBright;auto emitted=phosphorSignal(source,ctx.shapeSignal,ps);Image base=std::move(emitted.image);applyBeamSoftness(base,ctx,p.softness/100*6,.6);
 if(p.lineStructure!=3){LineStructureOptions lo;lo.direction=p.lineStructure==1?3:p.lineStructure==2?1:0;lo.spacing=p.lineSpacing;lo.density=p.density/100;lo.warp=p.lineWarp/100;lo.strength=.92;lo.levels=10;lo.compensate=.35;lo.shape=ctx.shapeSignal;applyLineStructure(base,ctx,lo,&emitted.signal);}
 auto o=extremeSignal(p);o.vDisplace=o.vDisplace*(.5+o.intensity);o.vFreq=3;Context c=ctx;SignalField field=buildSignalField(c,base.w,base.h,o);Image distorted=warpSignal(base,c,field,o);int dir=p.direction==2?1:-1;distorted=applySignalEchoes(distorted,c,field,(int)p.echoCount,p.echoSpacing,p.echoDecay/100,dir);applySignalDropouts(distorted,c,field);
 GrainOptions grain;grain.amount=p.noise/100;grain.size=1;grain.chroma=.3;grain.streak=4;grain.distribution=3;applyGrain(distorted,ctx,grain);applyStaticNoise(distorted,ctx,p.staticNoise/100,nullptr,true);applyDiffuse(distorted,ctx,p.softness/100*3.5,.55);Image out=distorted;
 ScanlineOptions scan;scan.spacing=p.spacing;scan.thickness=.55;scan.strength=p.scan/100;applyScanlines(out,ctx,scan);
 if(p.glow>0){BloomOptions bo;bo.threshold=.12;bo.knee=.3;bo.radius=p.glowSpread*ctx.unit*ctx.scale;bo.intensity=ctx.glow*(p.glow/100);bo.radii={.4,1.2,3.2};bo.weights={.45,.35,.3};auto t=hexToRgb(p.glowColor);bo.tint={t[0],t[1],t[2]};bo.tintMix=.6;auto bright=bloomBright(distorted,bo);std::array<std::vector<float>,3> add;for(int k=0;k<3;k++)add[k]=bloomSpread(bright[k],out.w,out.h,bo,k);bloomApply(out,add,bo);}
 spill(out,(p.hotCore/100)*1.3);ScreenShapeOptions sh;sh.vignette=p.vignette/100;sh.opaque=ctx.opaque;applyScreenShape(out,ctx,sh);shoulder(out,.85);return out;
}
}
