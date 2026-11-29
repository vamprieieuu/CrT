#include "crtpixel/effects/chroma.hpp"
#include "crtpixel/display.hpp"
#include "crtpixel/structures.hpp"
#include "crtpixel/effects_common.hpp"
#include <algorithm>
#include <cmath>

namespace crtpixel::effects {
namespace {
constexpr double PI=3.14159265358979323846;
int channelHash(double v){return (int)std::floor(v);}
double fragmentShift(const ChromaOptions&p,const Context&ctx,double yDoc,int c){
  if(p.fragments<=0)return 0;
  const double href=std::max(ctx.frameH,ctx.frameW*.5);
  const double bh=.008+std::pow(p.fragSize/100.0,1.4)*.09;
  const double yn=(yDoc-ctx.frameY)/std::max(1e-9,href);
  const int band=channelHash(yn/bh+hash2(channelHash(yn/(bh*3)),5,ctx.seed)*.8);
  if(hash2(band,7,ctx.seed)>(p.fragments/100.0)*.55)return 0;
  const double dir=hash2(band,3,ctx.seed)<.5?-1.0:1.0;
  return dir*(.25+hash2(band,11+c,ctx.seed))*(p.fragShift/100.0)*ctx.frameW*.05;
}
std::vector<float> planeBlur(const std::vector<float>&p,int w,int h,double sigma){return blur(p,w,h,sigma,sigma);}
}

double chromaMargin(const ChromaOptions&p,double U,double fw,double fh){
  const double sh=std::max({std::abs(p.redShift),std::abs(p.greenShift),std::abs(p.blueShift)})/100.0;
  return p.offset*sh*(1.8+(p.echo>0?.9:0))*U+(p.radial/100.0)*.012*std::max(fw,fh)+(p.fragShift/100.0)*fw*.06*(p.fragments>0?1.3:0)+(p.glowRadius*3+p.bleed*.1)*U;
}

Image renderChroma(const Image&source,const Context&ctx,const ChromaOptions&p){
  source.validate();
  Image a=source;
  applyTone(a,p.contrast,p.brightness,p.black,p.saturation);
  applyBeamSoftness(a,ctx,(p.softness/100.0)*4,.5);
  const int w=a.w,h=a.h; const size_t n=a.size();
  Image out(w,h);
  const bool edge=!ctx.opaque;
  const double th=p.angle*PI/180.0,ux=std::cos(th),uy=std::sin(th);
  const double weights[3]={p.redShift/100.0,p.greenShift/100.0,p.blueShift/100.0};
  const double d=p.offset*ctx.unit*ctx.scale;
  const double cx=(ctx.frameX+ctx.frameW*.5-ctx.originX)*ctx.scale;
  const double cy=(ctx.frameY+ctx.frameH*.5-ctx.originY)*ctx.scale;
  const double rk=(p.radial/100.0)*.012;
  std::vector<float> dark;
  if(p.shadows>0){dark.resize(n);for(size_t i=0;i<n;i++)dark[i]=std::max(0.f,a.a[i]-(.299f*a.r[i]+.587f*a.g[i]+.114f*a.b[i]));dark=planeBlur(dark,w,h,std::max(.5,ctx.unit*ctx.scale*1.5));}
  std::vector<double> frag((size_t)h*3);
  for(int y=0;y<h;y++)for(int c=0;c<3;c++)frag[(size_t)y*3+c]=fragmentShift(p,ctx,ctx.originY+(y+.5)/ctx.scale,c)*ctx.scale;
  const std::vector<float>* planes[3]={&a.r,&a.g,&a.b};
  std::vector<float>* outputs[3]={&out.r,&out.g,&out.b};
  for(int c=0;c<3;c++){
    const auto&P=*planes[c];auto&O=*outputs[c];const double dx=d*weights[c]*ux,dy=d*weights[c]*uy,kr=rk*weights[c];
    std::vector<float> alpha(edge?n:0);
    for(int y=0;y<h;y++){
      const double fx=frag[(size_t)y*3+c];
      for(int x=0;x<w;x++){
        const size_t i=(size_t)y*w+x;
        const double sx=x+.5-dx-fx-(x+.5-cx)*kr,sy=y+.5-dy-(y+.5-cy)*kr;
        float v=sample(P,w,h,sx,sy,edge);
        if(!dark.empty())v*=1.f-(float)(p.shadows/100.0*.75*std::min(1.0,(double)sample(dark,w,h,sx-dx*.8,sy-dy*.8,true)*1.4));
        O[i]=v;
        if(edge)alpha[i]=sample(a.a,w,h,sx,sy,true);
      }
    }
    if(edge)for(size_t i=0;i<n;i++)out.a[i]=std::max(out.a[i],alpha[i]);
  }
  if(!edge)std::fill(out.a.begin(),out.a.end(),1.f);
  if(p.echo>0){const double k=p.echo/100.0*.5;for(int c=0;c<3;c++)if(weights[c]!=0){auto ghost=shiftPlane(*planes[c],w,h,d*weights[c]*ux*2.7,d*weights[c]*uy*2.7,edge);auto&O=*outputs[c];std::vector<float> ga;if(edge)ga=shiftPlane(a.a,w,h,d*weights[c]*ux*2.7,d*weights[c]*uy*2.7,true);for(size_t i=0;i<n;i++){O[i]+=(float)(ghost[i]*k*std::max(0.0,1.0-(double)O[i]));if(edge)out.a[i]=std::max(out.a[i],(float)(ga[i]*k));}}}
  if(p.defocus>0){const double sg=p.defocus/100.0*2.6*ctx.unit*ctx.scale;out.g=planeBlur(out.g,w,h,sg*.35);out.b=planeBlur(out.b,w,h,sg);}
  if(p.bleed>0){auto lum=luma(out);const double len=p.bleed/100.0*7*ctx.unit*ctx.scale;for(auto*plane:outputs){std::vector<float> dif(n);for(size_t i=0;i<n;i++)dif[i]=(*plane)[i]-lum[i];auto sm=smearRows(dif,w,h,len,1);for(size_t i=0;i<n;i++)(*plane)[i]=std::max(0.f,lum[i]+sm[i]);}}
  if(p.fringe>0){const double k=p.fringe/100.0*1.6;for(size_t i=0;i<n;i++){const double al=out.a[i];if(al<=1e-4)continue;double r=out.r[i],g=out.g[i],b=out.b[i];double spread=(std::max({r,g,b})-std::min({r,g,b}))/al;double t=std::clamp((spread-.04)/(.45-.04),0.0,1.0);t=t*t*(3-2*t);double f=1+k*t,l=.299*r+.587*g+.114*b;out.r[i]=(float)std::max(0.0,l+(r-l)*f);out.g[i]=(float)std::max(0.0,l+(g-l)*f);out.b[i]=(float)std::max(0.0,l+(b-l)*f);}}
  applyDiffuse(out,ctx,(p.softness/100.0)*2.5,.45);
  Image display=out;
  ScanlineOptions scan;scan.spacing=p.spacing;scan.thickness=.5;scan.strength=p.scan/100.0;applyScanlines(display,ctx,scan);
  if(p.glow>0){BloomOptions bo;bo.threshold=.55;bo.knee=.3;bo.radius=p.glowRadius*ctx.unit*ctx.scale;bo.intensity=ctx.glow*(p.glow/100.0)*.9;bo.radii={.5,1.5,3};bo.weights={.5,.3,.2};bo.channelSpread={1.5,1,.75};bloom(display,out,bo);}
  shoulder(display,.85);
  return display;
}
}
