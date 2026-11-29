#include "crtpixel/effects/interference.hpp"
#include "crtpixel/display.hpp"
#include "crtpixel/signal.hpp"
#include <algorithm>
namespace crtpixel::effects {
static SignalOptions toSignal(const InterferenceOptions&p){SignalOptions o;o.intensity=p.intensity/100;o.displace=p.displace/100;o.tearAmount=p.tearAmount/100;o.tearFreq=p.tearFreq/100;o.fragSize=p.fragSize/100;o.stretch=p.stretch/100;o.duplicate=p.duplicate/100;o.interrupt=p.interrupt/100;o.jitter=p.jitter/100;o.variation=p.variation/100;o.wave=p.wave/100;o.waveFreq=p.waveFreq;o.vDisplace=p.vDisplace/100;o.position=p.position/100;o.spread=p.spread/100;o.rgb=p.rgb/100;o.direction=p.direction;o.region=p.region;return o;}
double interferenceMargin(const InterferenceOptions&p,double fw,double U){auto o=toSignal(p);return signalReach(o,(int)fw,U)+6*U;}
Image renderInterference(const Image&source,const Context&ctx,const InterferenceOptions&p){source.validate();Image base=source;ColorAdjust ca;ca.contrast=(p.contrast/100)*.8;ca.black=p.black/100;ca.saturation=p.saturation/100;colorAdjust(base,ca);applyBeamSoftness(base,ctx,(p.softness/100)*6,.6);
 auto o=toSignal(p);auto field=buildSignalField(ctx,base.w,base.h,o);o.vDisplace=o.vDisplace*o.intensity*2;o.vFreq=2.5;Image distorted=warpSignal(base,ctx,field,o);applySignalDropouts(distorted,ctx,field);
 std::vector<float> rows(distorted.h);double ref=std::max(1.0,ctx.unit*ctx.scale*25);for(int y=0;y<distorted.h;y++)rows[y]=(float)std::min(1.0,.12+std::abs(field.dx[y])/ref*.6+field.drop[y]+(std::abs(field.kx[y]-1)>1e-6?.4:0));applyStaticNoise(distorted,ctx,p.staticNoise/100,&rows,true);
 GrainOptions grain;grain.amount=p.noise/100;grain.size=1;grain.chroma=.4;grain.distribution=3;grain.streak=4;applyGrain(distorted,ctx,grain);applyDiffuse(distorted,ctx,(p.softness/100)*4,.55);
 ScanlineOptions scan;scan.spacing=p.spacing;scan.thickness=.5;scan.strength=p.scan/100;applyScanlines(distorted,ctx,scan);Image glowSrc=distorted;
 BloomOptions bo;bo.threshold=.7;bo.knee=.25;bo.radius=6*ctx.unit*ctx.scale;bo.intensity=.25*ctx.glow;auto bright=bloomBright(glowSrc,bo);std::array<std::vector<float>,3> add;for(int c=0;c<3;c++)add[c]=bloomSpread(bright[c],distorted.w,distorted.h,bo,c);bloomApply(distorted,add,bo);shoulder(distorted,.85);return distorted;
}
}
