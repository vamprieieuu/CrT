#include "crtpixel/effects/dither_family.hpp"
#include "crtpixel/effects_common.hpp"
#include "crtpixel/display.hpp"
#include <algorithm>
#include <cmath>
#include <array>
namespace crtpixel::effects { namespace {
constexpr double PI=3.14159265358979323846;
const std::array<int,16> B4{{0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5}};
double fract(double x){return x-std::floor(x);}
double ign(int x,int y){double v=52.9829189*std::fmod(.06711056*x+.00583715*y,1.0);return v-std::floor(v);}
double b4(int x,int y){return (B4[(y&3)*4+(x&3)]+.5)/16.;}
double b8(int x,int y){
 // Match dither.js exactly: construct the recursive 8x8 values, rank them
 // (stable by source index), then convert rank to the centred [0,1) map.
 static const std::array<double,64> ranked=[](){
  std::array<int,64> raw{},order{}; std::array<double,64> out{};
  for(int yy=0;yy<8;yy++)for(int xx=0;xx<8;xx++){
   int v=0,x0=xx,y0=yy;
   for(int bit=0;bit<3;bit++){int bx=x0&1,by=y0&1;v=v*4+(((bx^by)<<1)|by);x0>>=1;y0>>=1;}
   raw[yy*8+xx]=v;order[yy*8+xx]=yy*8+xx;
  }
  std::stable_sort(order.begin(),order.end(),[&](int a,int b){return raw[a]<raw[b];});
  for(int rank=0;rank<64;rank++)out[order[rank]]=(rank+.5)/64.0;
  return out;
 }();
 return ranked[(y&7)*8+(x&7)];
}
double dot(double x,double y,double r,double soft=.08){double d=std::hypot(x-.5,y-.5);return 1-smoothstep((float)(r-soft),(float)(r+soft),(float)d);}
double pdot(double x,double y,double rx=.38,double ry=.38,double soft=.28){double dx=(x-.5)/rx,dy=(y-.5)/ry;return 1-smoothstep((float)(1-soft),(float)(1+soft),(float)std::hypot(dx,dy));}
double mlv(double v,double t,int levels){double f=std::min(v,1.0)*levels,lo=std::floor(f);return (f-lo>t?lo+1:lo)/levels;}
using Stops=std::vector<std::array<double,4>>;
const Stops& stops(DitherLook k){static const Stops ember{{0,.02,0,0},{.3,.45,.04,0},{.55,.95,.3,.02},{.78,1,.62,.15},{1,1,.9,.6}},neon{{0,.02,0,.05},{.3,.45,.02,.5},{.55,.95,.15,.6},{.75,.3,.75,1},{1,.8,1,1}},bloom{{0,.03,0,.1},{.18,.3,.05,.7},{.36,.05,.35,1},{.54,0,.85,.7},{.7,.45,1,.2},{.86,1,.9,.15},{1,1,1,.85}},ocean{{0,.01,0,.06},{.3,.15,.05,.55},{.55,.6,.12,.7},{.75,1,.42,.45},{.9,1,.75,.6},{1,1,.95,.88}},contour{{0,0,.03,.1},{.35,0,.3,.75},{.65,.1,.72,1},{.88,.55,.95,1},{1,.9,1,1}},terrain{{0,0,.03,.02},{.3,.05,.3,.12},{.55,.35,.72,.15},{.78,.85,.95,.35},{1,1,1,.8}},green{{0,0,.02,0},{.4,.05,.45,.08},{.75,.3,.95,.3},{1,.85,1,.75}},snow{{0,0,.02,.04},{.4,.05,.35,.4},{.75,.45,.9,.9},{1,.95,1,1}},interlace{{0,.02,0,0},{.4,.5,.18,.02},{.75,1,.68,.25},{1,1,.96,.85}},lcd{{0,.03,.07,.04},{.34,.19,.33,.12},{.67,.47,.6,.2},{1,.78,.86,.45}},hex{{0,.02,0,.05},{.35,.55,.02,.6},{.65,.2,.55,1},{.85,.45,.95,1},{1,.95,1,1}},one{{0,0,0,0},{1,.86,.92,1}},stipple{{0,.02,0,0},{.35,.45,.12,.1},{.65,.95,.5,.42},{.85,1,.8,.7},{1,1,.97,.9}},aurora{{0,0,0,.04},{.3,.2,.05,.5},{.55,.05,.75,.45},{.8,.5,1,.6},{1,.9,1,.95}},edge{{0,0,0,.02},{.4,.2,.03,.45},{.7,.5,.2,.85},{1,.9,.8,1}},spectral{{0,.02,0,.08},{.25,.25,.05,.75},{.45,.95,.1,.55},{.65,1,.5,.1},{.82,.3,.95,.8},{1,.72,.95,1}};switch(k){case DitherLook::Ember:return ember;case DitherLook::NeonHaze:case DitherLook::SubpixelScatter:return neon;case DitherLook::Bloom:case DitherLook::Triad:return bloom;case DitherLook::Ripple:return ocean;case DitherLook::Contour:return contour;case DitherLook::Topo:return terrain;case DitherLook::Scanline:return green;case DitherLook::Snow:return snow;case DitherLook::Interlace:return interlace;case DitherLook::Lcd:return lcd;case DitherLook::Hex:return hex;case DitherLook::OneBit:return one;case DitherLook::Stipple:return stipple;case DitherLook::Aurora:return aurora;case DitherLook::EdgeSpark:return edge;case DitherLook::SpectralBayer:return spectral;default:return neon;}}
std::array<float,3> lutAt(const std::vector<float>& lut,double v){int i=std::clamp((int)std::round(std::clamp(v,0.0,1.0)*255),0,255)*3;return {lut[i],lut[i+1],lut[i+2]};}
double marginCell(DitherLook k,const DitherOptions&o){double m=o.cell*2.5+3;if(k==DitherLook::Aurora)m*=4;if(k==DitherLook::Ember||k==DitherLook::Stipple)m*=1.8;return m;}
Image auroraScreen(const Image& source,const Context&ctx,double cell,double wave,bool coarse){
 const int w=source.w,h=source.h; Image out=source; const size_t n=source.size();
 const double C=std::max(.8,cell*ctx.unit),scale=std::max(.001,ctx.scale);
 const double blurFactor=coarse?1.0:.5,sg=std::max(.5,C*blurFactor*scale);
 std::vector<float> alpha=source.a,intensity(n),flowL(n),flowA=source.a;
 for(size_t i=0;i<n;i++)intensity[i]=flowL[i]=std::max({source.r[i],source.g[i],source.b[i]});
 blurDirect(alpha,w,h,sg,sg);blurDirect(intensity,w,h,sg,sg);
 const double flowBlur=std::max(.5,C*3*scale);blurDirect(flowL,w,h,flowBlur,flowBlur);blurDirect(flowA,w,h,flowBlur,flowBlur);
 const int ns=std::clamp((int)std::ceil((1.0/scale/C)*4.0),1,4);const double inv=1.0/(ns*ns);
 const double energy=coarse?1.0:1.05,mean=PI*(coarse?.42*.42:.4*.4),comp=.3;
 const double gain=energy/std::pow(std::max(.0001,mean),comp),period=C*9;
 const std::uint32_t seed=ctx.seed*41u+7u;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  const size_t i=(size_t)y*w+x;const double a=source.a[i];if(a<=0)continue;
  const double Xc=ctx.originX+(x+.5)/scale,Yc=ctx.originY+(y+.5)/scale;
  const double lv=flowA[i]>1e-4?std::min(1.0,(double)flowL[i]/flowA[i]):0;
  const double dx=C*.4*valueNoise(Xc/period,Yc/period,seed);
  const double dy=C*(.4*valueNoise(Xc/period,Yc/period,seed+13)+1.4*lv);
  const double v=std::clamp((double)intensity[i]/std::max(1e-4,(double)alpha[i]),0.0,1.5);
  double acc=0;
  for(int sy=0;sy<ns;sy++)for(int sx=0;sx<ns;sx++){
   const double X=ctx.originX+(x+(sx+.5)/ns)/scale+dx;
   const double Y=ctx.originY+(y+(sy+.5)/ns)/scale+dy;
   const double cx=std::floor(X/C),wy=Y/C+std::sin((X-ctx.frameX)/(C*9))*wave,cy=std::floor(wy);
   const double fx=X/C-cx,fy=wy-cy;
   const double threshold=coarse?b4((int)cx,(int)cy):ign((int)cx,(int)cy);
   const double dotShape=coarse?pdot(fx,fy,.42,.42,.4):pdot(fx,fy,.4,.4,.25);
   acc+=mlv(v*(coarse?.9:1.0),threshold,2)*dotShape;
  }
  const double lit=acc*inv*gain,maximum=std::max({(double)source.r[i],(double)source.g[i],(double)source.b[i]})/a;
  const double ratio=maximum>.02?lit/maximum:0;
  out.r[i]=(float)(source.r[i]*ratio);out.g[i]=(float)(source.g[i]*ratio);out.b[i]=(float)(source.b[i]*ratio);
 }
 return out;
}
Image renderAurora(const Image&source,const Context&ctx,const DitherOptions&o){
 const double wave=(o.wave/100.0)*2.5,layerScale=std::clamp(o.layerScale/100.0,1.2,4.0);
 const double shapeScale=ctx.shapeSignal?.7:1.0;
 const Image fine=auroraScreen(source,ctx,o.cell*shapeScale,wave,false);
 const Image coarse=auroraScreen(source,ctx,o.cell*shapeScale*layerScale,wave,true);
 Image out=source;
 for(size_t i=0;i<source.size();i++){
  const double a=source.a[i];if(a<=0)continue;
  const double lf=std::max({(double)fine.r[i],(double)fine.g[i],(double)fine.b[i]}),lc=std::max({(double)coarse.r[i],(double)coarse.g[i],(double)coarse.b[i]});
  const double l0=std::max({(double)source.r[i],(double)source.g[i],(double)source.b[i]})/a;
  const double kf=.6+.4*std::min(1.0,l0),kc=.55*(1-.5*std::min(1.0,l0));
  out.r[i]=(float)(fine.r[i]*kf*.6+lf*.15*kf*.4+lc*.75*kc);
  out.g[i]=(float)(fine.g[i]*kf*.6+lf*1.0*kf*.4+lc*.25*kc);
  out.b[i]=(float)(fine.b[i]*kf*.6+lf*.55*kf*.4+lc*1.0*kc);
 }
 return out;
}
bool usesPhotoPalette(DitherLook k){switch(k){case DitherLook::Bloom:case DitherLook::Ember:case DitherLook::NeonHaze:case DitherLook::EdgeSpark:case DitherLook::Contour:case DitherLook::Ripple:case DitherLook::Topo:case DitherLook::Scanline:case DitherLook::Snow:case DitherLook::Interlace:case DitherLook::Lcd:case DitherLook::Hex:case DitherLook::OneBit:case DitherLook::Stipple:case DitherLook::Aurora:return true;default:return false;}}
double meanLight(const Image&im){double sl=0,sa=0;for(size_t i=0;i<im.size();i+=2){sl+=.299*im.r[i]+.587*im.g[i]+.114*im.b[i];sa+=im.a[i];}return sa>0?sl/sa:0;}
double rollTone(double v,double start,double limit){return v<=start?v:start+(limit-start)*(1-std::exp(-(v-start)/(limit-start)));}
void protectHighlights(Image&im,double start,double limit){for(size_t i=0;i<im.size();i++){double a=im.a[i];if(a<=0)continue;double m=std::max({im.r[i],im.g[i],im.b[i]})/a;if(m<=start)continue;double k=rollTone(m,start,limit)/m;im.r[i]=(float)(im.r[i]*k);im.g[i]=(float)(im.g[i]*k);im.b[i]=(float)(im.b[i]*k);}}
void mapDitherPalette(Image&im,const std::vector<float>&lut,const DitherOptions&o,const Context&ctx){const double sc=ctx.ink?0:std::clamp(o.sourceColor/100.0,0.0,1.0),hs=o.hue/120.0,gain=o.phosphorBright/100.0;for(size_t i=0;i<im.size();i++){double a=im.a[i];if(a<=0)continue;double r=im.r[i]/a,g=im.g[i]/a,b=im.b[i]/a,y=std::min(1.5,.299*r+.587*g+.114*b),e=rollTone(y*gain,.75,1.15)*a;if(ctx.ink){im.r[i]=im.g[i]=im.b[i]=(float)e;continue;}int t=std::clamp((int)std::lround((rollTone(y,.7,1.0)+hs)*255),0,255)*3;double cr=lut[t]*e,cg=lut[t+1]*e,cb=lut[t+2]*e;if(sc>0){double k=(e/std::max(1e-3,y))*.85;cr+=(r*k-cr)*sc;cg+=(g*k-cg)*sc;cb+=(b*k-cb)*sc;}im.r[i]=(float)cr;im.g[i]=(float)cg;im.b[i]=(float)cb;}}
std::array<float,3> ditherBlackTint(DitherLook k){switch(k){case DitherLook::Triad:return hexToRgb("#0a0614");case DitherLook::SubpixelScatter:return hexToRgb("#0a0420");case DitherLook::ArcadeBayer:return hexToRgb("#0a0614");case DitherLook::Bloom:return hexToRgb("#14002a");case DitherLook::Ember:return hexToRgb("#1a0500");case DitherLook::NeonHaze:return hexToRgb("#14002a");case DitherLook::SpectralBayer:return hexToRgb("#12082c");case DitherLook::EdgeSpark:return hexToRgb("#06041a");case DitherLook::ChromaNoise:return hexToRgb("#0c0620");case DitherLook::Contour:return hexToRgb("#020a20");case DitherLook::Ripple:return hexToRgb("#0a0420");case DitherLook::Topo:return hexToRgb("#020a04");case DitherLook::Scanline:return hexToRgb("#000a02");case DitherLook::Snow:return hexToRgb("#001014");case DitherLook::Interlace:return hexToRgb("#140600");case DitherLook::Lcd:return hexToRgb("#0a1408");case DitherLook::Hex:return hexToRgb("#100018");case DitherLook::OneBit:return hexToRgb("#000004");case DitherLook::Stipple:return hexToRgb("#14040a");case DitherLook::Aurora:return hexToRgb("#06001a");default:return {0.04f,0.02f,0.08f};}}
}
double ditherFamilyMargin(DitherLook k,const DitherOptions&o,const Context&c){return (marginCell(k,o)+o.bloomRadius*12+4)*c.unit;}
Image renderDitherFamily(DitherLook k,const Image&src,const Context&ctx,const DitherOptions&o){
 src.validate();Image signal=k==DitherLook::Aurora?renderAurora(src,ctx,o):src;
 // Source-faithful Color Bloom build() signal stage shared by all twenty dither looks.
 if(o.edgeGlow>0){const double amount=o.edgeGlow/100.0*1.8;for(auto*plane:{&signal.r,&signal.g,&signal.b}){auto blurred=blur(*plane,signal.w,signal.h,4*ctx.unit*ctx.scale,4*ctx.unit*ctx.scale);for(size_t i=0;i<signal.size();i++){double v=(*plane)[i]+amount*((*plane)[i]-blurred[i]);(*plane)[i]=(float)std::max(0.0,ctx.shapeSignal?std::min(v,(double)signal.a[i]):v);}}}
 const double lift=1-smoothstep(.18f,.5f,(float)meanLight(signal));ColorAdjust tone;tone.contrast=(o.contrast/100.0)*.9;tone.brightness=(o.brightness/100.0)*.7*(.4+.6*lift);tone.black=(o.black/100.0)*.8;tone.saturation=usesPhotoPalette(k)?0:(o.saturation/100.0)*1.2;tone.pivot=.38;tone.gain=1+(o.exposure/100.0)*1.5*(ctx.ink?.25:1.0)*(.2+.8*lift);if(!ctx.shapeSignal)colorAdjust(signal,tone);
 if(!ctx.shapeSignal)protectHighlights(signal,.72,1.08);
 if(o.artifacts>0||o.bleed>0){CompositeOptions comp;comp.artifact=(o.artifacts/100.0)*1.8;comp.bleed=(o.bleed/100.0)*5.0;comp.shift=(o.bleed/100.0)*2.0;comp.sub=8;applyComposite(signal,ctx,comp);}
 if(o.softness>0)applyBeamSoftness(signal,ctx,(o.softness/100.0)*6.0,.7);
 if(o.rgb>0){const double d=o.rgb*ctx.unit*ctx.scale;const bool zeroOutside=!ctx.opaque;signal.r=shiftPlane(signal.r,signal.w,signal.h,-d,0,zeroOutside);signal.b=shiftPlane(signal.b,signal.w,signal.h,d,0,zeroOutside);}
 if(o.chromatic>0){const double k=(o.chromatic/100.0)*.012;const bool zeroOutside=!ctx.opaque;signal.r=scalePlane(signal.r,signal.w,signal.h,k,zeroOutside);signal.b=scalePlane(signal.b,signal.w,signal.h,-k,zeroOutside);}
 const auto commonLut=k==DitherLook::Lcd?paletteLut(Stops{{0,1,1,1},{1,1,1,1}}):paletteLut(stops(k));if(usesPhotoPalette(k)||ctx.shapeSignal)mapDitherPalette(signal,commonLut,o,ctx);
 const Image signalImage=signal;Image im=signal;const int w=im.w,h=im.h;const double C=std::max(.8,o.cell*ctx.unit);const auto base=im;std::vector<float> L((size_t)w*h);for(size_t q=0;q<L.size();++q)L[q]=(k==DitherLook::Bloom||k==DitherLook::Lcd)?(.299f*base.r[q]+.587f*base.g[q]+.114f*base.b[q]):std::max({base.r[q],base.g[q],base.b[q]});std::vector<float> A=base.a;
 std::vector<float> auxL,auxA,topoGradient,edgeMagnitude,edgeAngle;
 auto prepareAux=[&](double sigma){auxL.resize(base.size());auxA=base.a;for(size_t i=0;i<base.size();i++)auxL[i]=std::max({base.r[i],base.g[i],base.b[i]});double radius=std::max(.5,sigma*ctx.unit*ctx.scale);blurDirect(auxL,w,h,radius,radius);blurDirect(auxA,w,h,radius,radius);};
 if(k==DitherLook::Contour)prepareAux(o.smooth);
 else if(k==DitherLook::Ripple)prepareAux(o.cell*2.5);
 else if(k==DitherLook::Topo){prepareAux(o.cell*3);topoGradient.resize(base.size());for(int yy=0;yy<h;yy++)for(int xx=0;xx<w;xx++){size_t i=(size_t)yy*w+xx;double l=auxA[i]>1e-4?std::min(.999,(double)auxL[i]/auxA[i]):0;double lx=auxA[(size_t)yy*w+std::min(w-1,xx+1)]>1e-4?std::min(.999,(double)auxL[(size_t)yy*w+std::min(w-1,xx+1)]/auxA[(size_t)yy*w+std::min(w-1,xx+1)]):0;double rx=auxA[(size_t)yy*w+std::max(0,xx-1)]>1e-4?std::min(.999,(double)auxL[(size_t)yy*w+std::max(0,xx-1)]/auxA[(size_t)yy*w+std::max(0,xx-1)]):0;double dy1=auxA[(size_t)std::min(h-1,yy+1)*w+xx]>1e-4?std::min(.999,(double)auxL[(size_t)std::min(h-1,yy+1)*w+xx]/auxA[(size_t)std::min(h-1,yy+1)*w+xx]):0;double dy0=auxA[(size_t)std::max(0,yy-1)*w+xx]>1e-4?std::min(.999,(double)auxL[(size_t)std::max(0,yy-1)*w+xx]/auxA[(size_t)std::max(0,yy-1)*w+xx]):0;(void)l;topoGradient[i]=(float)(std::hypot(lx-rx,dy1-dy0)*.5*ctx.scale);}}
 else if(k==DitherLook::SpectralBayer)prepareAux(o.cell*2);
 if(k==DitherLook::EdgeSpark){std::vector<float> edgeL(base.size());for(size_t i=0;i<base.size();i++)edgeL[i]=.299f*base.r[i]+.587f*base.g[i]+.114f*base.b[i];double radius=std::max(.5,o.edgeWidth*ctx.unit*ctx.scale);blurDirect(edgeL,w,h,radius,radius);edgeMagnitude.resize(base.size());edgeAngle.resize(base.size());double factor=ctx.scale*ctx.unit*.5*3.2;for(int yy=0;yy<h;yy++){int y0=std::max(0,yy-1)*w,y1=std::min(h-1,yy+1)*w;for(int xx=0;xx<w;xx++){size_t i=(size_t)yy*w+xx;double gx=(edgeL[(size_t)yy*w+std::min(w-1,xx+1)]-edgeL[(size_t)yy*w+std::max(0,xx-1)])*factor,gy=(edgeL[(size_t)y1+xx]-edgeL[(size_t)y0+xx])*factor;edgeMagnitude[i]=(float)std::min(1.0,std::hypot(gx,gy));edgeAngle[i]=(float)std::atan2(gy,gx);}}}
 double blurFactor=k==DitherLook::ArcadeBayer?.4:.5;double g=std::max(.5,C*blurFactor*ctx.scale);blurDirect(L,w,h,g,g);blurDirect(A,w,h,g,g);
 auto cellCoord=[&](double X,double Y){return std::pair<int,int>{(int)std::floor(X/C),(int)std::floor(Y/C)};};
 auto cov=[&](double X,double Y,double v,int ch,size_t pixelIndex)->double{auto [cx,cy]=cellCoord(X,Y);double fx=X/C-cx,fy=Y/C-cy;switch(k){case DitherLook::Triad:{double sw=std::clamp(o.stripe/100.0,.05,.98);double sx=fx*3-ch;if(sx<0||sx>=1)return 0;return mlv(v,b4(cx+ch*2,cy+ch),3)*pdot(sx,fy,sw/2,.38,.28);}
 case DitherLook::SubpixelScatter:{double t=ign(cx*3+ch*7,cy+ch*13),k=std::clamp(o.contrastD/100.0,0.0,1.0),s=.5*(1-k)+.02;return (k>.5?mlv(v,t,2):smoothstep((float)(t-s),(float)(t+s),(float)v))*pdot(fx,fy,.38,.38,.28);}
 case DitherLook::ArcadeBayer:{double rr=.5-std::clamp(o.gap,0.0,30.0)/100.0,ax=(fx-.5)/rr,ay=(fy-.5)/rr,q=ax*ax*ax*ax+ay*ay*ay*ay;return mlv(v,b8(cx,cy),std::max(2,o.levels-1))*(1-smoothstep(.452f,1.36f,(float)q));}
 case DitherLook::Ember:{double a=o.angle*PI/180,ux=(X*std::cos(a)+Y*std::sin(a))/C,uy=(-X*std::sin(a)+Y*std::cos(a))/C;return dot(ux-std::floor(ux),uy-std::floor(uy),.62*o.dotSize/100*std::sqrt(std::min(1.0,v)),.06);}
 case DitherLook::NeonHaze:{double d=mlv(v,ign(cx,cy),2)*pdot(fx,fy,.38,.38,.28)/.76,solid=o.solid/100*smoothstep((float)(o.haze/100-.15),(float)(o.haze/100+.1),(float)v);return d*(1-solid)+std::min(1.0,v)*solid;}
 case DitherLook::SpectralBayer:{double t=b4((ch==1?cy:cx)+ch*o.offset,(ch==1?cx:cy)+ch*o.offset*2);return mlv(v,t,2)*pdot(fx,fy,.38,.38,.28);}
 case DitherLook::ChromaNoise:{int dr=(int)std::round((o.chromaOff/100.0)*4);int channelX=cx+(ch-1)*dr;return mlv(v,ign(channelX+ch*101,cy+ch*57),2)*pdot(fx,fy,.38,.38,.28);}
 case DitherLook::EdgeSpark:{double t=ign(cx,cy);return mlv(v,t,2)*pdot(fx,fy,.38,.38,.28);}
 case DitherLook::OneBit:{double t=ign(cx,cy);if(v<=t)return 0;return 1-smoothstep(.41f,1.46f,(float)(std::pow((fx-.5)/.44,4)+std::pow((fy-.5)/.44,4)));}
 case DitherLook::Contour:{double l=auxA[pixelIndex]>1e-4?auxL[pixelIndex]/auxA[pixelIndex]:0;double phase=l*o.levels+Y/(C*6),width=std::min(.9,v);return 1-smoothstep((float)(width-.1),(float)(width+.1),(float)fract(phase));}
 case DitherLook::Ripple:{double l=auxA[pixelIndex]>1e-4?auxL[pixelIndex]/auxA[pixelIndex]:0,wave=Y/C+l*(o.ripple/100.0)*4,cyw=std::floor(wave),u=X/C+(((int)cyw)&1)*.5,cxw=std::floor(u),r0=.6*o.dotSize/100.0;return dot(u-cxw,wave-cyw,r0*std::sqrt(std::min(1.0,v)),.1);}
 case DitherLook::Topo:{double l=auxA[pixelIndex]>1e-4?std::min(.999,(double)auxL[pixelIndex]/auxA[pixelIndex]):0;double nb=std::max(2.0,o.bands),band=std::floor(l*nb),cb=C*(1+(nb-1-band)*.1),tx=std::floor(X/cb),ty=std::floor(Y/cb);double lit=mlv(v,b4((int)tx,(int)ty),2)*pdot(X/cb-tx,Y/cb-ty,.38,.38,.28);double G=topoGradient[pixelIndex];if(o.contours>0&&G>1e-6){double f=l*nb,dist=std::abs(f-std::round(f))/(nb*G),line=1-smoothstep((float)(C*.18),(float)(C*.42),(float)dist);lit=std::max(lit,o.contours/100.0*line);}return lit;}
 case DitherLook::Scanline:{double cy=std::floor(Y/C),fy=Y/C-cy;if(fy<.15||fy>.85)return 0;double jt=o.jitter/100.0*1.5,off=(hash2((int)cy,3,o.seed)-.5)*jt*o.dash,u=X/(C*o.dash)+off,cx=std::floor(u);return mlv(v,ign((int)cx,(int)cy),2)*pdot(u-cx,fy,.47,.32,.3);}
 case DitherLook::Snow:{double frameH=ctx.frameH>0?ctx.frameH:std::max(1.0,h/ std::max(.001,ctx.scale)),yn=(Y-ctx.frameY)/frameH,ba=o.bandsAmt/100.0*.45,rl=o.roll/100.0*.5,band=(hash2((int)std::floor(yn*23),7,o.seed)-.5)*2*ba,bar=rl*std::exp(-std::pow((fract(yn+.3)-.5)/.08,2)),vv=v*(1+band)+bar*.6;return (vv>hash2(cx,cy,o.seed+31)?1:0)*pdot(fx,fy,.4,.4,.25);}
 case DitherLook::Interlace:{int row=(int)std::floor(Y/C),odd=row&1;double fo=o.field/100.0*1.5,u=X/C+odd*fo,cx=std::floor(u);return mlv(v,b4((int)cx+odd*2,(row>>1)+odd),2)*pdot(u-cx,Y/C-row,.46,.3,.25);}
 case DitherLook::Hex:{double rt=std::sqrt(3.0),q=(X*rt/3-Y/3)/C,r=Y*2/(3*C),yy=-q-r;int rx=(int)std::round(q),ry=(int)std::round(yy),rz=(int)std::round(r);double dx=std::abs(rx-q),dy=std::abs(ry-yy),dz=std::abs(rz-r);if(dx>dy&&dx>dz)rx=-ry-rz;else if(dy>dz)ry=-rx-rz;else rz=-rx-ry;double px=C*rt*(rx+rz/2.0),py=C*1.5*rz,d=std::hypot(X-px,Y-py)/C,fill=(o.cellFill/100.0)*.5;return mlv(v,ign(rx*3+rz,rz*5-rx),2)*(1-smoothstep((float)(fill*.8),(float)fill,(float)(d*.5)));}
 case DitherLook::Stipple:{double sc=o.scatter/100*.35,px=.5+(hash2(cx,cy,o.seed+5)-.5)*2*sc,py=.5+(hash2(cx,cy,o.seed+7)-.5)*2*sc,r=.42*o.dotSize/100*(.7+.5*std::min(1.0,v));if(v*1.1<hash2(cx,cy,o.seed+3))return 0;return 1-smoothstep((float)(r*.85),(float)r,(float)std::hypot(fx-px,fy-py));}
 case DitherLook::Lcd:{double gap=o.gap/100.0;return (fx>gap&&fx<1-gap&&fy>gap&&fy<1-gap)?1:0;}
 default:return pdot(fx,fy);}};
 const bool per=k==DitherLook::Triad||k==DitherLook::SubpixelScatter||k==DitherLook::ArcadeBayer||k==DitherLook::SpectralBayer||k==DitherLook::ChromaNoise; const auto colorLut=paletteLut(stops(k));
 std::vector<float> channel[3];if(per){channel[0]=base.r;channel[1]=base.g;channel[2]=base.b;for(int c=0;c<3;c++)blurDirect(channel[c],w,h,g,g);}
 // The JS screen integrates the lit share over a 1..4 sample footprint.
 // Preserve that behaviour at reduced preview scales instead of evaluating
 // only the pixel centre (which made fine screens visibly flicker/alias).
 double energy=1.0, mean=1.0, comp=1.0;
 const double pdotArea038=PI*.38*.38;
 switch(k){
 case DitherLook::Triad: energy=1.05; mean=PI*(std::clamp(o.stripe/100.0,.30,.95)/2.0)*.38/3.0; comp=.3; break;
 case DitherLook::SubpixelScatter: energy=.95; mean=pdotArea038; comp=.3; break;
 case DitherLook::ArcadeBayer:{double rr=.5-std::clamp(o.gap/100.0,0.0,.30);mean=(PI*rr*rr*.92+(1-PI/4)*rr*rr*4*.5);comp=.3;break;}
 case DitherLook::Bloom: mean=std::pow(pdotArea038,.6); break;
 case DitherLook::Ember: energy=1;mean=.95;break;
 case DitherLook::NeonHaze: mean=1;break;
 case DitherLook::SpectralBayer: energy=1.05;mean=pdotArea038;comp=.3;break;
 case DitherLook::EdgeSpark: energy=o.interior/100.0*(ctx.shapeSignal?1.6:1.0);mean=pdotArea038;comp=.3;break;
 case DitherLook::ChromaNoise: energy=1;mean=pdotArea038;comp=.3;break;
 case DitherLook::Contour: energy=1.05;mean=1;comp=0;break;
 case DitherLook::Ripple: energy=1;mean=.9;break;
 case DitherLook::Topo: energy=1.05;mean=pdotArea038;comp=.3;break;
 case DitherLook::Scanline: energy=1;mean=.62;break;
 case DitherLook::Snow: energy=1;mean=PI*.4*.4;comp=.3;break;
 case DitherLook::Interlace: energy=1.05;mean=PI*.46*.30;comp=.3;break;
 case DitherLook::Lcd: mean=std::pow(std::max(.01,1-2*o.gap/100.0),2);break;
 case DitherLook::Hex: energy=1.05;mean=PI*std::pow(std::clamp((o.cellFill/100.0)*.5,.01,.5),2)/(std::sqrt(3.0)/2)*.95;comp=.3;break;
 case DitherLook::OneBit: energy=1.05;mean=.72;comp=.3;break;
 case DitherLook::Aurora: energy=1.05;mean=PI*.4*.4;comp=.3;break;
 case DitherLook::Stipple: energy=1.1;mean=PI*std::pow(.42*o.dotSize/100.0,2)*.75;comp=.5;break;
 }
 const double screenGain=energy/std::pow(std::max(.0001,mean),comp);
 const double wobble=(k==DitherLook::ArcadeBayer?.12:(k==DitherLook::Lcd?.1:o.wobble));
 const double flowAmount=(k==DitherLook::ArcadeBayer?.35:(k==DitherLook::Lcd?.3:o.flow));
 const double foot=1.0/std::max(.001,ctx.scale);
 const int ss=k==DitherLook::Contour?3:4;const int ns=std::clamp((int)std::ceil((foot/C)*ss),1,4);
 const double invSamples=1.0/(ns*ns);
 // Source flow field: low-frequency smooth displacement plus a light-driven
 // vertical push. Coordinates and seed match dither.js flowField().
 std::vector<float> flowL((size_t)w*h),flowA=base.a;
 for(size_t i=0;i<flowL.size();++i)flowL[i]=std::max({base.r[i],base.g[i],base.b[i]});
 const double flowBlur=std::max(.5,C*3*ctx.scale);
 blurDirect(flowL,w,h,flowBlur,flowBlur);blurDirect(flowA,w,h,flowBlur,flowBlur);
 const std::uint32_t flowSeed=ctx.seed*41u+7u; const double flowPeriod=C*9;
 if(k!=DitherLook::Aurora) for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  size_t i=(size_t)y*w+x;double a=base.a[i];if(a<=0)continue;
  const double Xc=ctx.originX+(x+.5)/std::max(.001,ctx.scale),Yc=ctx.originY+(y+.5)/std::max(.001,ctx.scale);
  double lv=flowA[i]>1e-4?std::min(1.0,(double)flowL[i]/flowA[i]):0;
  double dx=C*wobble*valueNoise(Xc/flowPeriod,Yc/flowPeriod,flowSeed);
  double dy=C*(wobble*valueNoise(Xc/flowPeriod,Yc/flowPeriod,flowSeed+13)+flowAmount*lv);
  double v=A[i]>1e-4?L[i]/A[i]:0;v=std::clamp(v,0.0,1.5);if(k==DitherLook::OneBit)v=std::clamp(v+o.bias/100.0*.4,0.0,1.2);double out[3]{};
  if(k==DitherLook::Bloom||k==DitherLook::Lcd){
   double rr=0,gg=0,bb=0;double q=std::clamp(v,0.0,1.0);
   q=k==DitherLook::Bloom?std::min(.92,std::max(0.0,q*.82+o.hue/120)):std::clamp(q+o.hue/120,0.0,1.0);
   int steps=k==DitherLook::Bloom?std::max(2,o.paletteSteps):4;double f=q*(steps-1),lo=std::floor(f);
   for(int sy=0;sy<ns;sy++)for(int sx=0;sx<ns;sx++){
    double X=ctx.originX+(x+(sx+.5)/ns)/std::max(.001,ctx.scale)+dx;
    double Y=ctx.originY+(y+(sy+.5)/ns)/std::max(.001,ctx.scale)+dy;
    int cx=(int)std::floor(X/C),cy=(int)std::floor(Y/C);
    double quant=(f-lo>b4(cx,cy)?lo+1:lo)/(steps-1);
    double shape=k==DitherLook::Lcd?cov(X,Y,v,0,i):pdot(X/C-cx,Y/C-cy,.38,.38,.28);
    auto rgb=lutAt(colorLut,quant);const double emission=k==DitherLook::Lcd?1.0:quant;rr+=rgb[0]*emission*shape;gg+=rgb[1]*emission*shape;bb+=rgb[2]*emission*shape;
   }
   double paletteGain=1.0/std::max(.0001,mean);out[0]=rr*invSamples*a*paletteGain;out[1]=gg*invSamples*a*paletteGain;out[2]=bb*invSamples*a*paletteGain;
  }else if(per){
   for(int c=0;c<3;c++){
    double vc=std::clamp(channel[c][i]/std::max(1e-4,(double)A[i]),0.0,1.2),acc=0;
    for(int sy=0;sy<ns;sy++)for(int sx=0;sx<ns;sx++){
     double X=ctx.originX+(x+(sx+.5)/ns)/std::max(.001,ctx.scale)+dx;
     double Y=ctx.originY+(y+(sy+.5)/ns)/std::max(.001,ctx.scale)+dy;
     acc+=cov(X,Y,vc,c,i);
    }
    out[c]=acc*invSamples*a*screenGain;
   }
  }else{
   double acc=0;
   for(int sy=0;sy<ns;sy++)for(int sx=0;sx<ns;sx++){
    double X=ctx.originX+(x+(sx+.5)/ns)/std::max(.001,ctx.scale)+dx;
    double Y=ctx.originY+(y+(sy+.5)/ns)/std::max(.001,ctx.scale)+dy;
    acc+=cov(X,Y,v,0,i);
   }
   double q=acc*invSamples*screenGain;
   double mx=std::max({(double)base.r[i],(double)base.g[i],(double)base.b[i]})/a,scale=mx>.02?q/mx:0;out[0]=base.r[i]*scale;out[1]=base.g[i]*scale;out[2]=base.b[i]*scale;
  }
  const bool applyPalette=k==DitherLook::Ember||k==DitherLook::NeonHaze||k==DitherLook::EdgeSpark||k==DitherLook::Contour||k==DitherLook::Ripple||k==DitherLook::Topo||k==DitherLook::Scanline||k==DitherLook::Snow||k==DitherLook::Interlace||k==DitherLook::Hex||k==DitherLook::OneBit||k==DitherLook::Stipple||k==DitherLook::Aurora;
  if(applyPalette){double lum=std::max({out[0],out[1],out[2]})/std::max(1e-4,a);auto color=lutAt(colorLut,lum);for(int c=0;c<3;c++)out[c]=color[c]*lum*a;}
  if(k==DitherLook::SpectralBayer&&o.spectral>0){double lum=std::max({out[0],out[1],out[2]})/std::max(1e-4,a),tone=auxA[i]>1e-4?std::min(1.0,(double)auxL[i]/auxA[i]):0;auto color=lutAt(colorLut,.12+tone*.7);double mix=o.spectral/100.0*.85;for(int c=0;c<3;c++)out[c]+=(color[c]*lum*a-out[c])*mix;}
  im.r[i]=(float)out[0];im.g[i]=(float)out[1];im.b[i]=(float)out[2];
 }
 if(k==DitherLook::EdgeSpark){double ke=o.edge/100.0*3.2,scale=std::max(.001,ctx.scale);for(int y=0;y<h;y++)for(int x=0;x<w;x++){size_t i=(size_t)y*w+x;double a=im.a[i];if(a<=0)continue;double m=std::min(1.0,(double)edgeMagnitude[i]*ke);if(m<=.01)continue;double X=ctx.originX+(x+.5)/scale,Y=ctx.originY+(y+.5)/scale,t=ign((int)std::floor(X/C)+17,(int)std::floor(Y/C)+5),lit=ctx.scale<.7?m:(m>t?1:0),hue=fract(edgeAngle[i]/(2*PI)+.5);double hh=hue*6,hr=std::clamp(std::abs(hh-3)-1.0,0.0,1.0),hg=std::clamp(2.0-std::abs(hh-2),0.0,1.0),hb=std::clamp(2.0-std::abs(hh-4),0.0,1.0);im.r[i]+=(float)(lit*(.15+hr)*a*1.1);im.g[i]+=(float)(lit*(.15+hg)*a*1.1);im.b[i]+=(float)(lit*(.15+hb)*a*1.1);}}
 if(k==DitherLook::SubpixelScatter||k==DitherLook::ArcadeBayer){PhosphorOptions m;m.type=k==DitherLook::SubpixelScatter?"slot":"shadow";m.size=k==DitherLook::SubpixelScatter?3:2.2;m.strength=o.mask/100;m.compensate=k==DitherLook::SubpixelScatter?.85:.9;applyPhosphorMask(im,ctx,m);}
 // Display stage from Color Bloom build(): structure, scanlines, shadow grain, diffusion.
 if(o.scan>0){ScanlineOptions sl;sl.spacing=o.spacing;sl.thickness=.55;sl.strength=o.scan/100.0;applyScanlines(im,ctx,sl);}
 if(o.noise>0){GrainOptions gr;gr.amount=o.noise/100.0;gr.size=o.grainSize;gr.chroma=.5;gr.distribution=1;gr.streak=3;applyGrain(im,ctx,gr);}
 if(o.softness>0)applyDiffuse(im,ctx,(o.softness/100.0)*3.5,.55);
 // Both bloom and halation use the pre-display signal image, not the dithered display copy.
 if(o.bloom>0){BloomOptions bo;bo.threshold=.15+(o.threshold/100.0)*.8;bo.knee=.3;bo.radius=std::max(.5,o.bloomRadius*ctx.unit*ctx.scale);bo.intensity=ctx.glow*(o.bloom/100.0)*1.6;bo.channelSpread={1.35,1,.8};bo.radii={.3,1,2.6};bo.weights={.5,.35,.25};auto bright=bloomBright(signalImage,bo);std::array<std::vector<float>,3> spread;for(int c=0;c<3;c++)spread[c]=bloomSpread(bright[c],w,h,bo,c);bloomApply(im,spread,bo);}
 if(o.halation>0){BloomOptions ho;ho.threshold=.3;ho.knee=.3;ho.radius=std::max(.5,o.bloomRadius*ctx.unit*ctx.scale*2.5);ho.intensity=ctx.glow*(o.halation/100.0)*.65;ho.channelSpread={1,1,1};ho.radii={1,1.8};ho.weights={.6,.4};auto bright=bloomBright(signalImage,ho);std::array<std::vector<float>,3> spread;for(int c=0;c<3;c++)spread[c]=bloomSpread(bright[c],w,h,ho,c);bloomApply(im,spread,ho);}
 if(o.tintAmount>0&&!ctx.ink){const auto tint=ditherBlackTint(k);const double amount=(o.tintAmount/100.0)*.9;for(size_t i=0;i<im.size();i++){double a=im.a[i];if(a<=0)continue;double l=std::min(1.0,std::max({im.r[i],im.g[i],im.b[i]})/a),d=(1-l)*(1-l)*amount*a;im.r[i]+=(float)(tint[0]*d);im.g[i]+=(float)(tint[1]*d);im.b[i]+=(float)(tint[2]*d);}}
 ScreenShapeOptions shape;shape.vignette=o.vignette/100.0;shape.opaque=ctx.opaque;applyScreenShape(im,ctx,shape);
 spill(im,k==DitherLook::ArcadeBayer?.4:.22);shoulder(im,k==DitherLook::ArcadeBayer?.82:.8);return im;
}
}
