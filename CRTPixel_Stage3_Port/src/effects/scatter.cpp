#include "crtpixel/effects/scatter.hpp"
#include "crtpixel/display.hpp"
#include "crtpixel/structures.hpp"
#include "crtpixel/effects_common.hpp"
#include <algorithm>
#include <cmath>
namespace crtpixel::effects {
namespace { constexpr double PI=3.14159265358979323846; double fractD(double x){return x-std::floor(x);} double clamp01d(double x){return std::clamp(x,0.0,1.0);} }
double scatterMargin(const ScatterOptions&p,double U){return (p.glowSpread*4+24*(p.frag/100.0)+8)*U;}
Image renderScatter(const Image&source,const Context&ctx,const ScatterOptions&p){
 source.validate();Image a=source;applyTone(a,p.contrast,p.brightness,p.black,0);int w=a.w,h=a.h;size_t n=a.size();auto L=luma(a);
 double lift=ctx.opaque?sourceAutoGain(L,a.a,.85):1;for(size_t i=0;i<n;i++)L[i]=(float)std::min((double)a.a[i],(double)L[i]*lift);
 auto Lb=blur(L,w,h,std::max(.5,ctx.unit*ctx.scale*.8),std::max(.5,ctx.unit*ctx.scale*.8));double lv=.15+(1-p.range/100.0)*.7;
 auto sd=signedDistanceField(blur(L,w,h,std::max(.5,ctx.unit*ctx.scale*1.2),std::max(.5,ctx.unit*ctx.scale*1.2)),w,h,(float)lv);
 std::vector<float>near;if(!ctx.opaque)near=blur(a.a,w,h,std::max(.5,ctx.unit*ctx.scale*8),std::max(.5,ctx.unit*ctx.scale*8));
 Image out(w,h);auto pc=hexToRgb(p.phosphorColor);double gain=p.phosphorBright/100.0,Pc=p.spacing*ctx.unit,ct=p.contour/100.0,Pd=p.pointSize*ctx.unit*2,dens=p.scatter/100.0,clu=p.clusters/100.0,shp=p.shadowPts/100.0,pdr=Pd*ctx.scale,base=p.base/100.0*.5,fr=p.frag/100.0,zz=p.zigzag/100.0;
 double Wc=26*ctx.unit,Hc=21*ctx.unit,lw=std::max(.35*ctx.unit,.6),foot=1/ctx.scale,dotGap=ctx.unit*3.4,pv=p.vLines/100.0*.45,ph=p.hLines/100.0*.45;
 auto cover=[&](double d){return std::max(0.0,std::min(d+foot/2,lw)-std::max(d-foot/2,-lw))/foot;};
 int ns=pdr>=2.5?patternSamples(ctx,p.pointSize*ctx.unit):1;
 for(int y=0;y<h;y++){
  double Y=ctx.originY+(y+.5)/ctx.scale,bh=ctx.unit*(3+9*hash2((int)std::floor(Y/(ctx.unit*12)),1,ctx.seed));int fb=(int)std::floor(Y/bh);double dx=0;
  if(hash2(fb,2,ctx.seed)<fr*.45)dx+=(hash2(fb,3,ctx.seed)*2-1)*fr*22*ctx.unit;
  if(hash2(fb,4,ctx.seed)<zz*.5)dx+=(std::abs(fractD(Y/(ctx.unit*2.2))-.5)*2-.5)*zz*7*ctx.unit;
  double hk=std::floor(Y/Hc),hy=(hk+.2+.6*hash2((int)hk,13,ctx.seed))*Hc,hOn=ph>0&&hash2((int)hk,11,ctx.seed)<ph?cover(Y-hy):0;
  for(int x=0;x<w;x++){
   size_t i=(size_t)y*w+x;double X=ctx.originX+(x+.5)/ctx.scale,xs=x+.5-dx*ctx.scale,al=sample(a.a,w,h,xs,y+.5,true),l=al>1e-3?clamp01d(sample(Lb,w,h,xs,y+.5,!ctx.opaque)/al):0;
   out.a[i]=ctx.opaque?1.f:(float)al;double e=base*l*al;
   if(ct>0&&al>1e-3){double sdv=sample(sd,w,h,xs,y+.5,false)/ctx.scale;double wgt=smoothstep((float)(lv-.12),(float)(lv+.18),(float)l);if(wgt>0)e+=lineAverage(sdv/Pc,1/(Pc*ctx.scale),.32+.25*l,.16)*wgt*ct*(.55+.45*l)*al;}
   if(dens>0&&al>1e-3){double cl=clu>0?1-clu+clu*1.7*smoothstep(-.35f,.55f,(float)valueNoise((X-dx)/(ctx.unit*15),Y/(ctx.unit*15),ctx.seed+21u)):1;double prob=clamp01d(dens*cl*(shp*.25*(1-l)+1.1*std::pow(l,.85))),rad=.5*p.pointSize*ctx.unit*(.7+.6*l);
    if(ns==1&&pdr<2.5)e+=prob*std::min(1.0,PI*rad*rad*.447/(Pd*Pd))*.8*al;
    else {double acc=0;for(int syi=0;syi<ns;syi++)for(int sxi=0;sxi<ns;sxi++){double Xs=X-dx+((sxi+.5)/ns-.5)/ctx.scale,Ys=Y+((syi+.5)/ns-.5)/ctx.scale;int ci=(int)std::floor(Xs/Pd),cj=(int)std::floor(Ys/Pd);if(hash2(ci,cj,ctx.seed+31u)>=prob)continue;double px=(ci+.33+.34*hash2(ci,cj,ctx.seed+41u))*Pd,py=(cj+.33+.34*hash2(ci,cj,ctx.seed+51u))*Pd,dd=std::hypot(Xs-px,Ys-py);acc+=(1-smoothstep((float)(rad*.3),(float)rad,(float)dd))*(.6+.4*hash2(ci,cj,ctx.seed+61u));}e+=acc/(ns*ns)*al;}
   }
   if(pv>0||hOn>0){double nr=near.empty()?1:std::min(1.0,(double)near[i]*2.5);if(nr>0){int vk=(int)std::floor(X/Wc);if(pv>0&&hash2(vk,9,ctx.seed)<pv){double vx=(vk+.2+.6*hash2(vk,10,ctx.seed))*Wc,vl=cover(X-vx);if(vl>0)e+=vl*(.25+.35*hash2(vk,12,ctx.seed))*(.55+.45*valueNoise(.5,Y/(ctx.unit*40),ctx.seed+static_cast<std::uint32_t>(vk)))*nr;}if(hOn>0)e+=hOn*.45*nr*(foot>dotGap*.5?.4:fractD(X/dotGap)<.4?1:0);}}
   double v=e*gain;out.r[i]=(float)(pc[0]*v);out.g[i]=(float)(pc[1]*v);out.b[i]=(float)(pc[2]*v);
  }
 }
 applyDiffuse(out,ctx,p.softness/100.0*1.8,.45);Image display=out;
 if(p.glow>0){Image glowSrc=out;double sg=p.pointSize*ctx.unit*2*ctx.scale*.6;if(sg>=.5)for(auto*pl:{&glowSrc.r,&glowSrc.g,&glowSrc.b})blurDirect(*pl,w,h,sg,sg);BloomOptions bo;bo.threshold=.12;bo.knee=.3;bo.radius=p.glowSpread*ctx.unit*ctx.scale;bo.intensity=ctx.glow*(p.glow/100.0)*1.1;bo.radii={.25,1,2.6};bo.weights={.5,.3,.2};auto gc=hexToRgb(p.glowColor);bo.tint={gc[0],gc[1],gc[2]};bo.tintMix=ctx.ink?0:.7;bloom(display,glowSrc,bo);}
 spill(display,.8);shoulder(display,.86);return display;
}
}
