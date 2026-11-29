#include "crtpixel/signal.hpp"
#include <algorithm>
#include <cmath>
namespace crtpixel { namespace {
struct Rng { uint32_t s; double next(){ return (mulberryNext(s)+0.5)/4294967296.0; } };
double vnoise(double x,std::uint32_t seed){return valueNoise(x,0.371,seed);}
double distAt(int mode,double yn,double pos,double spread,const std::vector<std::array<double,3>>& bursts){
 if(mode==1){double sp=.04+spread*.5;return std::exp(-std::pow((yn-pos)/sp,2));}
 if(mode==2){double d=.3;for(auto q:bursts)d=std::max(d,q[2]*std::exp(-std::pow((yn-q[0])/q[1],2)));return d;}return 1;
}
}
SignalField buildSignalField(const Context& ctx,int w,int h,const SignalOptions&o){
 SignalField f; auto alloc=[&](std::vector<float>&v,float x){v.assign(h,x);}; alloc(f.dx,0);alloc(f.kx,1);alloc(f.cx,0);alloc(f.sy,0);alloc(f.sep,0);alloc(f.drop,0);alloc(f.dropKind,0);alloc(f.echo,0);alloc(f.echoStep,1);
 Rng rng{ctx.seed*9973u+17u}; std::vector<std::array<double,3>> bursts;
 if(o.region==2){int n=3+int(rng.next()*4);for(int i=0;i<n;i++)bursts.push_back({rng.next(),(.02+rng.next()*.08)*(.4+o.spread*1.6),.5+rng.next()*.5});}
 const double FW=ctx.frameW>0?ctx.frameW:w, FH=ctx.frameH>0?ctx.frameH:h, FY=ctx.frameY; const double href=std::max(FH,FW*.5), span=FH/href, base=.006+std::pow(o.fragSize,1.4)*.11;
 const double sum=1+o.tearAmount+o.stretch+o.duplicate+o.interrupt+o.echo;
 double y=-.02; int guard=0;
 while(y<span+.02 && guard++<100000){double hg=base*std::exp((rng.next()*2-1)*(.6+o.variation*1.2)), c=y+hg*.5;double d=distAt(o.region,c/span,o.position,o.spread,bursts);
  bool active=rng.next()<clamp(float((.12+o.tearFreq*1.1)*(.25+.75*d)*(.45+o.intensity)),0,1);
  if(active){double pick=rng.next()*sum;BandKind kind=BandKind::Shift;std::array<std::pair<BandKind,double>,6> choices{{{BandKind::Shift,1},{BandKind::Tear,o.tearAmount},{BandKind::Stretch,o.stretch},{BandKind::Duplicate,o.duplicate},{BandKind::Dropout,o.interrupt},{BandKind::Echo,o.echo}}};for(auto q:choices){if(pick<q.second){kind=q.first;break;}pick-=q.second;}
   double sign=rng.next()<.5?-1:1;if(o.direction<0)sign=-1;if(o.direction>0)sign=1;double mag=(.15+.85*std::pow(rng.next(),1.6-o.variation*.8))*sign*(.45+.55*d);
   f.bands.push_back({y,y+hg,mag,1+(rng.next()*2-1)*.9*o.stretch,rng.next(),.12+rng.next()*.6,(rng.next()<.5?-1:1)*(.03+rng.next()*.25),rng.next(),.6+rng.next(),d,kind});
  } y+=hg;
 }
 size_t bi=0; const std::uint32_t seed=ctx.seed*3u+11u;double hd=o.displace*o.intensity, lines=h/std::max(1.0,ctx.unit*2.2);
 for(int yy=0;yy<h;yy++){double Y=ctx.originY+(yy+.5)/ctx.scale,yn=(Y-FY)/FH,yb=(Y-FY)/href;while(bi<f.bands.size()&&f.bands[bi].y1<yb)bi++;const SignalBand*b=bi<f.bands.size()&&f.bands[bi].y0<=yb?&f.bands[bi]:nullptr;double dd=distAt(o.region,yn,o.position,o.spread,bursts);
  double env=1-o.variation*.6+o.variation*.6*(.5+.5*fbm1(yn*3.1,seed)),off=0;
  if(o.wave>0){double yw=(Y-FY)/std::max(1.0,FW);double ph=6.283185307179586*o.waveFreq*yw+o.variation*2.5*fbm1(yn*2.2,seed+5)+seed;off+=o.wave*.05*w*std::sin(ph)*env*(.45+.55*dd);}
  if(o.jitter>0)off+=o.jitter*ctx.unit*12*fbm1(yn*lines,seed+9)*(.3+.7*dd);
  double srcY=Y,k=1,c=w*.5,s=0,e=o.echoAll?o.echo*(.55+.45*dd):0,es=1;
  if(b){double t=(yb-b->y0)/std::max(1e-6,b->y1-b->y0),amp=b->mag*hd*.4*w,inner=1+.15*vnoise(t*4,seed+int(bi));switch(b->kind){case BandKind::Shift:off+=amp*inner;break;case BandKind::Tear:off+=amp*1.6*std::pow(t,1.8)*inner*(.5+o.tearAmount);break;case BandKind::Stretch:off+=amp*.4;srcY=FY+(b->y0+(yb-b->y0)*b->ky)*href;k=b->kx;c=b->cx*w;break;case BandKind::Duplicate:off+=amp*.5;srcY=Y+b->src*href*(.3+o.duplicate);break;case BandKind::Dropout:off+=amp*.3;f.drop[yy]=clamp(float(std::abs(b->mag)*(.4+o.interrupt)*(1-std::pow(std::abs(t*2-1),6))),0,1);f.dropKind[yy]=b->dropKind;break;case BandKind::Echo:off+=amp*.3;e=std::max(e,double(clamp(float(std::abs(b->mag)*.7+o.echo*.6),0,1)));es=b->echoK;break;}s=std::abs(amp)*.06;}
  f.dx[yy]=float(off*ctx.scale);f.kx[yy]=float(k);f.cx[yy]=float((c-ctx.originX)*ctx.scale);f.sy[yy]=float((srcY-ctx.originY)*ctx.scale);f.sep[yy]=float(o.rgb*(s+ctx.unit*(.8+2.2*dd*o.intensity))*ctx.scale);f.echo[yy]=float(e);f.echoStep[yy]=float(es);
 }
 return f;
}
Image warpSignal(const Image&im,const Context&ctx,const SignalField&f,const SignalOptions&o){im.validate();Image out(im.w,im.h);double vAmp=o.vDisplace*.035*im.h*ctx.scale;std::uint32_t seed=ctx.seed*7u+2u;std::vector<double> dy(im.w,0);if(vAmp>.05)for(int x=0;x<im.w;x++){double FW=ctx.frameW>0?ctx.frameW:im.w;double xn=(ctx.originX+(x+.5)/ctx.scale-ctx.frameX)/FW;dy[x]=vAmp*std::sin(6.283185307179586*o.vFreq*xn+3*fbm1(xn*2,seed))*(.6+.4*fbm1(xn*5,seed+1));}
 for(int y=0;y<im.h;y++){double k=1/f.kx[y],c=f.cx[y],d=f.dx[y],sp=f.sep[y],sy=f.sy[y]+.5;for(int x=0;x<im.w;x++){int i=y*im.w+x;double sx=c+(x+.5-c)*k-d,yy=sy-dy[x];out.r[i]=sample(im.r,im.w,im.h,sx+sp,yy,!o.opaque);out.g[i]=sample(im.g,im.w,im.h,sx,yy,!o.opaque);out.b[i]=sample(im.b,im.w,im.h,sx-sp,yy,!o.opaque);if(o.opaque)out.a[i]=1;else{float a=sample(im.a,im.w,im.h,sx,yy,true);out.a[i]=sp>.05?std::max({a,sample(im.a,im.w,im.h,sx+sp,yy,true),sample(im.a,im.w,im.h,sx-sp,yy,true)}):a;}}}return out;}
void applySignalDropouts(Image&im,const Context&ctx,const SignalField&f){for(int y=0;y<im.h;y++){double d=f.drop[y],kind=f.dropKind[y];if(d<=.001)continue;double Y=ctx.originY+(y+.5)/ctx.scale;for(int x=0;x<im.w;x++){int i=y*im.w+x;float a=im.a[i];if(a<=0)continue;double xn=(ctx.originX+(x+.5)/ctx.scale)/(ctx.unit*40),n=.5+.5*vnoise(xn+Y*.37,ctx.seed*17u+5u);if(kind<.45){float q=float(1-d*(.6+.4*n));im.r[i]*=q;im.g[i]*=q;im.b[i]*=q;}else if(kind<.75){float q=float(d*smoothstep(.35,.9,n)*.9*a);im.r[i]+=q;im.g[i]+=q;im.b[i]+=q;}else{float q=float((n-.5)*d*a);im.r[i]=std::max(0.f,im.r[i]*float(1-d*.5)+q+float(d*.25*a));im.g[i]=std::max(0.f,im.g[i]*float(1-d*.5)+q+float(d*.25*a));im.b[i]=std::max(0.f,im.b[i]*float(1-d*.5)+q+float(d*.25*a));}}}}
Image applySignalEchoes(const Image&im,const Context&ctx,const SignalField&f,int count,double step,double decay,int direction){Image out=im;count=std::max(0,count);double base=step*ctx.unit*ctx.scale;for(int y=0;y<im.h;y++){double e=f.echo[y];if(e<=.01)continue;double st=base*f.echoStep[y];for(int j=1;j<=count;j++){double wt=e*std::pow(decay,j-1);if(wt<.02)break;double off=st*j*(direction?direction:-1);for(int x=0;x<im.w;x++){double sx=x+off;for(int c=0;c<4;c++){const auto&src=c==0?im.r:c==1?im.g:c==2?im.b:im.a;auto&dst=c==0?out.r:c==1?out.g:c==2?out.b:out.a;float v=sample(src,im.w,im.h,sx,y,true)*float(wt);dst[y*im.w+x]=std::max(dst[y*im.w+x],v);}}}}return out;}
double signalReach(const SignalOptions&o,int w,double U){double hd=o.displace*o.intensity;return w*(hd*.4*(1.6*(.5+o.tearAmount)))*.6+o.wave*.05*w+(o.echo?o.echo*U*1.6:0);}
}
