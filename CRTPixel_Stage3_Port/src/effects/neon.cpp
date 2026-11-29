#include "crtpixel/effects/neon.hpp"
#include "crtpixel/display.hpp"
#include "crtpixel/structures.hpp"
#include "crtpixel/effects_common.hpp"
#include <algorithm>
#include <cmath>
namespace crtpixel::effects {
namespace { double clamp01d(double x){return std::clamp(x,0.0,1.0);} }
double neonMargin(const NeonOptions&p,double U){return (p.glowRadius*4+p.secondaryOffset*3+2)*U;}
Image renderNeon(const Image&source,const Context&ctx,const NeonOptions&p){
  source.validate(); Image a=source; applyTone(a,p.contrast,0,p.black,0);
  const int w=a.w,h=a.h;const size_t n=a.size(); auto L=luma(a);
  if(ctx.opaque){double gain=sourceAutoGain(L,a.a,.85);if(gain>1)for(float&v:L)v=(float)std::min(1.0,(double)v*gain);}
  else for(size_t i=0;i<n;i++)L[i]=(float)(.55*std::min((double)L[i],(double)a.a[i])+.45*a.a[i]);
  const double sg=p.edgeWidth*ctx.unit*ctx.scale*.6;
  auto fine=imageGradient(L,w,h,sg).magnitude;
  auto coarse=imageGradient(L,w,h,sg*3).magnitude;
  auto outer=imageGradient(L,w,h,std::max(sg*2,p.secondaryOffset*ctx.unit*ctx.scale)).magnitude;
  const double det=p.detail/100.0;
  std::vector<float>E(n),E2(n),edgeK(n);
  for(size_t i=0;i<n;i++){E[i]=(float)std::max(fine[i]*(.35+.65*det),coarse[i]*(1-det*.5));E2[i]=(float)std::max(0.0,(double)outer[i]-E[i]*.8);}
  Image out(w,h);out.a=a.a;
  auto pc=hexToRgb(p.primary),sc=hexToRgb(p.secondary);
  const double threshold=p.threshold/100.0*.5,gain=p.edgeIntensity/100.0*1.3;
  const double secondary=p.secondaryAmt/100.0*.9,interior=p.interior/100.0*.9,bg=p.background/100.0*.8;
  const double src=ctx.ink?0:p.sourceColor/100.0,core=ctx.ink?0:p.tubeCore/100.0*.8;
  const double cell=p.lineSpacing*ctx.unit*.8,brk=p.breakup/100.0;
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    size_t i=(size_t)y*w+x;double e=clamp01d((E[i]-threshold)/std::max(.05,1-threshold));e=std::pow(e,.7)*gain;
    if(brk>0&&cell*ctx.scale>1.2){double X=ctx.originX+(x+.5)/ctx.scale,Y=ctx.originY+(y+.5)/ctx.scale;e*=1-brk*.8*hash2((int)std::floor(X/cell),(int)std::floor(Y/cell),ctx.seed);}else if(brk>0)e*=1-brk*.4;
    edgeK[i]=(float)e;
  }
  for(size_t i=0;i<n;i++){
    const double al=a.a[i],e=edgeK[i],e2=clamp01d((E2[i]-threshold*.6)*1.6)*secondary,l=al>1e-3?clamp01d(L[i]/al):0;
    double r=pc[0]*e+sc[0]*e2,g=pc[1]*e+sc[1]*e2,b=pc[2]*e+sc[2]*e2;
    if(src>0&&al>1e-3){double k=e/std::max(.05,l);r+=((a.r[i]/al)*k-pc[0]*e)*src;g+=((a.g[i]/al)*k-pc[1]*e)*src;b+=((a.b[i]/al)*k-pc[2]*e)*src;}
    const double iv=interior*std::pow(l,1.3)*al*.6,it=std::min(1.0,l*1.3);
    r+=(sc[0]+(pc[0]-sc[0])*it)*iv+a.r[i]*bg;g+=(sc[1]+(pc[1]-sc[1])*it)*iv+a.g[i]*bg;b+=(sc[2]+(pc[2]-sc[2])*it)*iv+a.b[i]*bg;
    if(core>0){double k=core*smoothstep(.55,1.25,(float)e);r+=k;g+=k;b+=k;}
    out.r[i]=(float)r;out.g[i]=(float)g;out.b[i]=(float)b;
  }
  LineStructureOptions lines;lines.direction=0;lines.spacing=p.lineSpacing;lines.density=.62;lines.strength=p.structure/100.0;lines.compensate=.5;lines.fullFrame=true;applyLineStructure(out,ctx,lines);
  applyDiffuse(out,ctx,p.softness/100.0*2.2,.5);
  Image glowSource=out,display=out;
  if(p.glow>0){BloomOptions bo;bo.threshold=.08;bo.knee=.3;bo.radius=p.glowRadius*ctx.unit*ctx.scale;bo.intensity=ctx.glow*(p.glow/100.0)*1.3;bo.radii={.18,.7,2.2,4.5};bo.weights={.4,.3,.25,.15};bo.tint={pc[0],pc[1],pc[2]};bo.tintMix=ctx.ink?0:.6;bloom(display,glowSource,bo);}
  spill(display,p.hotCore/100.0*1.4);shoulder(display,.85);return display;
}
}
