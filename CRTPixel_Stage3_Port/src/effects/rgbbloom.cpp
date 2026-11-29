#include "crtpixel/effects/rgbbloom.hpp"
#include "crtpixel/display.hpp"
#include "crtpixel/structures.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace crtpixel::effects {
namespace {
constexpr double PRIM[3][3]={{1.6,.3,.4},{.35,1.5,.45},{.4,.55,1.8}};
double sat(double x){return x<=.85?x:.85+.15*(1-std::exp(-(x-.85)/.15));}
double prof(double d,double r){double t=d/std::max(.02,r);return t>=1?0:std::exp(-3*t*t)*(1-smoothstep(.75f,1.f,(float)t));}
double tableLook(const std::array<float,33>&t,double v){double x=std::clamp(v,0.0,1.0)*32;int i=std::min(31,(int)std::floor(x));return t[(size_t)i]+(t[(size_t)i+1]-t[(size_t)i])*(x-i);}
std::array<float,33> meanTable(double size,double resp){std::array<float,33>t{};constexpr int S=24;for(int k=0;k<33;k++){double l=k/32.0,r=.5*size*(1-resp*.55*(1-l)),m=0;for(int y=0;y<S;y++)for(int x=0;x<S;x++){double u=(x+.5)/S-.5,v=(y+.5)/S-.5;m+=prof(std::sqrt(u*u+v*v*.75),r);}t[(size_t)k]=(float)(m/(S*S));}return t;}
std::array<float,33> litTable(double size,double resp,double comp){std::array<float,33>t{};constexpr int S=24;for(int k=0;k<33;k++){double l=k/32.0,r=.5*size*(1-resp*.55*(1-l)),m=0;for(int y=0;y<S;y++)for(int x=0;x<S;x++){double u=(x+.5)/S-.5,v=(y+.5)/S-.5;m+=sat(l*comp*prof(std::sqrt(u*u+v*v*.75),r));}t[(size_t)k]=(float)(m/(S*S));}return t;}
void hue(double r,double g,double b,double l,const double tint[3],double out[3]){double il=1/std::max(1e-3,l),x=r*il*tint[0],y=g*il*tint[1],z=b*il*tint[2],m=std::max({x,y,z,1e-3});out[0]=x/m;out[1]=y/m;out[2]=z/m;}
}
double rgbBloomMargin(const RgbBloomOptions&p,double U){return(p.bloomRadius*3+p.glintLen*3+p.fringeWidth*2+p.pitch*2)*U;}
Image renderRgbBloom(const Image&source,const Context&ctx,const RgbBloomOptions&p){
 source.validate();Image a=source;ColorAdjust ca;ca.contrast=(p.contrast/100.0)*.8;ca.black=p.black/100.0;ca.brightness=(p.brightness/100.0)*.6;ca.saturation=p.saturation/100.0;colorAdjust(a,ca);
 const int w=a.w,h=a.h;const size_t n=a.size();const double U=ctx.unit,s=ctx.scale,P=p.pitch*U,Pr=P*s,size=p.dotSize/100.0,resp=p.response/100.0,den=p.density/100.0;
 if(p.fringe>0){auto L=luma(a);if(!ctx.opaque)for(size_t i=0;i<n;i++)L[i]=.5f*L[i]+.5f*a.a[i];double fw=p.fringeWidth*U*s;auto g=imageGradient(L,w,h,std::max(.5,fw*.8));double k=p.fringe/100.0*fw*1.6;Image shifted=a;for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=(size_t)y*w+x;double dx=g.gx[i]*k,dy=g.gy[i]*k;shifted.r[i]=sample(a.r,w,h,x+.5+dx,y+.5+dy,!ctx.opaque);shifted.b[i]=sample(a.b,w,h,x+.5-dx,y+.5-dy,!ctx.opaque);if(!ctx.opaque)shifted.a[i]=std::max({a.a[i],sample(a.a,w,h,x+.5+dx,y+.5+dy,true),sample(a.a,w,h,x+.5-dx,y+.5-dy,true)});}a=std::move(shifted);}
 applyBeamSoftness(a,ctx,(p.softness/100.0)*3,.7);
 Image cell=a;double sg=Pr*.4;if(sg>=.5)for(auto*pl:{&cell.r,&cell.g,&cell.b,&cell.a})*pl=blur(*pl,w,h,sg,sg);
 Image out(w,h),smooth(w,h);out.a=a.a;smooth.a=a.a;
 auto mt=meanTable(size,resp);double comp=.92/std::max(.05,tableLook(mt,1));auto lt=litTable(size,resp,comp);
 const bool light=p.displayMode=="light";const double gap=light?.8:.03,cm=ctx.ink?0:p.clusters/100.0,cs=p.clusterSize*U,hy=P*.866;const int ns=Pr<2.4?0:Pr<14?2:1;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=(size_t)y*w+x;double al=cell.a[i],er=0,eg=0,eb=0;if(al>1e-4){double cr=cell.r[i]/al,cg=cell.g[i]/al,cb=cell.b[i]/al,l=std::min(1.0,std::max({cr,cg,cb})),mean[3]={};for(int q=0;q<3;q++){double tint[3]={1+(PRIM[q][0]-1)*cm,1+(PRIM[q][1]-1)*cm,1+(PRIM[q][2]-1)*cm},hc[3];hue(cr,cg,cb,l,tint,hc);for(int c=0;c<3;c++)mean[c]+=hc[c]/3.0;}double e=al*tableLook(lt,l);er=e*mean[0];eg=e*mean[1];eb=e*mean[2];smooth.r[i]=(float)((a.r[i]*(1-den)+er*den)*(1-gap)+a.r[i]*gap);smooth.g[i]=(float)((a.g[i]*(1-den)+eg*den)*(1-gap)+a.g[i]*gap);smooth.b[i]=(float)((a.b[i]*(1-den)+eb*den)*(1-gap)+a.b[i]*gap);}}
 if(ns==0)out=smooth;else{for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=(size_t)y*w+x;double er=0,eg=0,eb=0;for(int sy=0;sy<ns;sy++)for(int sx=0;sx<ns;sx++){double Y=ctx.originY+(y+(sy+.5)/ns)/s,X=ctx.originX+(x+(sx+.5)/ns)/s;int row=(int)std::floor(Y/hy);double off=(row&1)?.5:0;int col=(int)std::floor(X/P-off);double u=X/P-off-col-.5,v=Y/hy-row-.5,rx=((col+off+.5)*P-ctx.originX)*s,ry=((row+.5)*hy-ctx.originY)*s,al=sample(cell.a,w,h,rx,ry,true);if(al<=1e-3)continue;double cr=sample(cell.r,w,h,rx,ry,!ctx.opaque)/al,cg=sample(cell.g,w,h,rx,ry,!ctx.opaque)/al,cb=sample(cell.b,w,h,rx,ry,!ctx.opaque)/al,l=std::min(1.0,std::max({cr,cg,cb}));double d=prof(std::sqrt(u*u+v*v*.75),.5*size*(1-resp*.55*(1-l)));double tint[3]={1,1,1};if(cm>0){double vn=valueNoise((col+off)*P/cs,row*hy/cs,ctx.seed+77u)*.5+.5;int prim=std::min(2,(int)std::floor((vn*.65+hash2(col,row,ctx.seed)*.35)*3));for(int c=0;c<3;c++)tint[c]=1+(PRIM[prim][c]-1)*cm;}double hc[3];hue(cr,cg,cb,l,tint,hc);double k=al*sat(l*comp*d);er+=k*hc[0];eg+=k*hc[1];eb+=k*hc[2];}double q=1.0/(ns*ns);out.r[i]=(float)((a.r[i]*(1-den)+er*q*den)*(1-gap)+a.r[i]*gap);out.g[i]=(float)((a.g[i]*(1-den)+eg*q*den)*(1-gap)+a.g[i]*gap);out.b[i]=(float)((a.b[i]*(1-den)+eb*q*den)*(1-gap)+a.b[i]*gap);}}
 if(p.glints>0){double thr=.35+(p.glintThr/100.0)*.6,len=p.glintLen*U*s;for(int c=0;c<3;c++){std::vector<float>hot(n);const auto&pl=c==0?cell.r:c==1?cell.g:cell.b;for(size_t i=0;i<n;i++)hot[i]=(float)(std::max(0.0,(double)pl[i]-thr*std::max(.001,(double)cell.a[i]))*2);auto hz=hot,vt=hot;blurDirect(hz,w,h,len,0);blurDirect(vt,w,h,0,len);auto&dst=c==0?out.r:c==1?out.g:out.b;double k=p.glints/100.0*1.6*ctx.glow;for(size_t i=0;i<n;i++)dst[i]+=(float)((hz[i]+vt[i])*k);}}
 if(p.bloom>0){Image glow=ns==0?smooth:out;double k=1+(ctx.ink?0:p.bloomSat/100.0*1.4);for(size_t i=0;i<n;i++){double l=.299*glow.r[i]+.587*glow.g[i]+.114*glow.b[i];glow.r[i]=(float)std::max(0.0,l+(glow.r[i]-l)*k);glow.g[i]=(float)std::max(0.0,l+(glow.g[i]-l)*k);glow.b[i]=(float)std::max(0.0,l+(glow.b[i]-l)*k);}BloomOptions bo;bo.threshold=.3;bo.knee=.35;bo.radius=p.bloomRadius*U*s;bo.intensity=ctx.glow*p.bloom/100.0*1.2;bo.radii={.4,1.2,3};bo.weights={.45,.35,.3};bo.channelSpread={1.3,1,1.25};bloom(out,glow,bo);}
 applyDiffuse(out,ctx,(p.softness/100.0)*1.2,.3);shoulder(out,.86);return out;
}
}
