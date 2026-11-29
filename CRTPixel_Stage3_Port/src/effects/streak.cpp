#include "crtpixel/effects/streak.hpp"
#include "crtpixel/display.hpp"
#include "crtpixel/structures.hpp"
#include <algorithm>
#include <cmath>
namespace crtpixel::effects {
namespace {
constexpr double PI=3.14159265358979323846;
std::array<double,3> color(const std::string&s){auto c=hexToRgb(s);return {c[0],c[1],c[2]};}
float soft(float a,float b,float x){return smoothstep(a,b,x);}
}
double streakMargin(const StreakOptions&p,double U){return (p.streakLen*2.2+p.echoSpacing*3+p.bloomRadius*3)*U;}
Image renderStreak(const Image&source,const Context&ctx,const StreakOptions&p){
 source.validate();Image a=source;ColorAdjust ca;ca.contrast=p.contrast/100.0;ca.black=p.black/100.0;ca.brightness=p.brightness/100.0;ca.saturation=p.saturation/100.0;colorAdjust(a,ca);
 const int w=a.w,h=a.h;const size_t n=a.size();auto c1=color(p.color1),c2=color(p.color2);const double U=ctx.unit,S=ctx.scale;
 double amb=ctx.ink?0:p.ambient/100.0*.4,cl=.299*c1[0]+.587*c1[1]+.114*c1[2];
 if(amb>0)for(size_t i=0;i<n;i++){double al=a.a[i];if(al<=0)continue;double l=.299*a.r[i]+.587*a.g[i]+.114*a.b[i],k=l/std::max(.05,cl)*amb;a.r[i]=(float)(a.r[i]*(1-amb)+c1[0]*k+c1[0]*.025*amb*al);a.g[i]=(float)(a.g[i]*(1-amb)+c1[1]*k+c1[1]*.025*amb*al);a.b[i]=(float)(a.b[i]*(1-amb)+c1[2]*k+c1[2]*.025*amb*al);}
 applyBeamSoftness(a,ctx,p.softness/100.0*4,.6);
 Image dots=a;double P=p.dotSize*U,ds=p.dotStrength/100.0,cv=ctx.ink?0:p.dotColor/100.0;int ns=patternSamples(ctx,P*.5);ns=std::clamp(ns,1,8);
 if(ds>0&&P*S>=1.0){for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=(size_t)y*w+x;if(a.a[i]<=0)continue;double ar=0,ag=0,ab=0;for(int sy=0;sy<ns;sy++)for(int sx=0;sx<ns;sx++){double X=ctx.originX+(x+(sx+.5)/ns)/S,Y=ctx.originY+(y+(sy+.5)/ns)/S;int row=(int)std::floor(Y/(P*.866)),col=(int)std::floor(X/P-((row&1)?.5:0));double off=(row&1)?.5:0,u=X/P-off-col-.5,v=Y/(P*.866)-row-.5,d=std::sqrt(u*u+v*v*.75),prof=1-soft(.23f,.46f,(float)d);double hsh=hash2(col,row,ctx.seed),tint=hsh*5;std::array<double,3> t={1,1,1};if(tint>=1&&tint<2)t={1,.5,1};else if(tint>=2&&tint<3)t={.55,.8,1.15};else if(tint>=3&&tint<4)t={.8,1.1,.65};else if(tint>=4)t={1.15,.8,.6};ar+=prof*(1+(t[0]-1)*cv);ag+=prof*(1+(t[1]-1)*cv);ab+=prof*(1+(t[2]-1)*cv);}double q=1.25/(ns*ns);dots.r[i]*=(float)(1-ds+ds*ar*q);dots.g[i]*=(float)(1-ds+ds*ag*q);dots.b[i]*=(float)(1-ds+ds*ab*q);}}
 ScanlineOptions scan;scan.spacing=std::max(1.2,p.dotSize*.866);scan.thickness=.55;scan.strength=p.scan/100.0;applyScanlines(dots,ctx,scan);
 auto L=luma(a);std::vector<float> bright(n);double thr=.15+p.threshold/100.0*.75,knee=.25;for(size_t i=0;i<n;i++){double m=std::max({a.r[i],a.g[i],a.b[i]});bright[i]=(float)(m<=thr-knee?0:m<thr+knee?(m-thr+knee)*(m-thr+knee)/(4*knee):m-thr);}
 double len=p.streakLen*U*S,bal=p.balance/100.0;auto smear=[&](double scale){auto r=smearRows(bright,w,h,len*scale,1);auto l=smearRows(bright,w,h,len*scale,-1);for(size_t i=0;i<n;i++){double v=std::abs(bal)>.98?(bal>0?r[i]:l[i]):r[i]*(1+bal)*.5+l[i]*(1-bal)*.5;r[i]=(float)std::max(0.0,v-bright[i]*.85);}return r;};
 auto s1=smear(.18),s2=smear(.6),s3=smear(1.8);std::vector<float> flare(n);if(p.flare>0){std::vector<float>hot(n);for(size_t i=0;i<n;i++)hot[i]=bright[i]*bright[i]*2.2f;flare=smearRows(hot,w,h,len*3.2,0);}
 Image out=dots;double st=p.streak/100.0*2.6,ec=p.echoes/100.0*2.4,prob=p.echoRows/100.0*.4,fk=p.flare/100.0*3;
 for(int y=0;y<h;y++){double Y=ctx.originY+(y+.5)/S,rowH=U*1.1;int rb=(int)std::floor(Y/rowH);double row=ec>0&&hash2(rb,3,ctx.seed)<prob?(0.4+.6*hash2(rb,5,ctx.seed))*ec:0;double dash=U*(3+14*hash2(rb,7,ctx.seed));int fr=(int)std::floor(Y/(U*1.4));double flareRow=hash2(fr,19,ctx.seed)<.3?.5+.5*hash2(fr,23,ctx.seed):0;for(int x=0;x<w;x++){size_t i=(size_t)y*w+x;double r=(c1[0]*s1[i]*1.2+c2[0]*s2[i])*st,g=(c1[1]*s1[i]*1.2+c2[1]*s2[i])*st,b=(c1[2]*s1[i]*1.2+c2[2]*s2[i])*st;if(!flare.empty()&&flareRow>0){double f=flare[i]*fk*flareRow;r+=f*(.55+.45*c1[0]);g+=f*(.55+.45*c1[1]);b+=f*(.55+.45*c1[2]);}if(row>0){double X=ctx.originX+(x+.5)/S;double on=hash2((int)std::floor(X/dash),rb,ctx.seed+1u)<.6?1:.15;double sp=p.echoSpacing*U*S;double e=(sample(s2,w,h,x+.5-sp,y+.5,true)+.6*sample(s2,w,h,x+.5+sp*1.7,y+.5,true)+.9*s3[i])*row*on;r+=(.5+.5*c1[0])*e;g+=(.5+.5*c1[1])*e;b+=(.5+.5*c1[2])*e;}out.r[i]+=(float)(r*ctx.glow);out.g[i]+=(float)(g*ctx.glow);out.b[i]+=(float)(b*ctx.glow);}}
 if(p.bloom>0){BloomOptions bo;bo.threshold=.2+p.threshold/100.0*.6;bo.knee=.3;bo.radius=p.bloomRadius*U*S;bo.intensity=ctx.glow*p.bloom/100.0*1.1;bo.radii={.4,1.3,3};bo.weights={.45,.35,.3};bo.tint={c1[0],c1[1],c1[2]};bo.tintMix=ctx.ink?0:.25;bloom(out,a,bo);}
 applyStaticNoise(out,ctx,p.noise/100.0*.5,nullptr,true);double hot=p.hotCore/100.0;for(size_t i=0;i<n;i++){double m=std::max({out.r[i],out.g[i],out.b[i]}),al=std::max({(double)out.a[i],m,1e-4}),k=hot*soft(.55f,1.f,(float)(m/al));out.r[i]+=(float)((m-out.r[i])*k);out.g[i]+=(float)((m-out.g[i])*k);out.b[i]+=(float)((m-out.b[i])*k);}spill(out,hot);shoulder(out,.85);return out;
}
}
