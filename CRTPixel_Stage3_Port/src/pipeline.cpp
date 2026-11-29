#include "crtpixel/pipeline.hpp"
#include "crtpixel/display.hpp"
#include <algorithm>
#include <cmath>
namespace crtpixel {
RenderResolve resolveOutput(bool hasAlpha,bool isText,bool emission,bool shape,AlphaMode am,SignalMode sm){RenderResolve r;r.alphaMode=hasAlpha?am:AlphaMode::Opaque;if(hasAlpha&&am==AlphaMode::Auto)r.alphaMode=AlphaMode::Expand;if(sm==SignalMode::Auto){if(isText&&shape)r.signal=SignalMode::Shape;else if(isText&&emission)r.signal=SignalMode::Shape;else if(isText)r.signal=SignalMode::Color;else r.signal=SignalMode::Color;}else r.signal=sm;return r;}
double fillLuma(const Image&im){im.validate();double sum=0,n=0;for(size_t i=0;i<im.size();i+=3){double a=im.a[i];if(a<.5)continue;sum+=(.299*im.r[i]+.587*im.g[i]+.114*im.b[i])/a;n++;}return n?sum/n:1;}
double alphaCoverage(const Image&im,int x0,int y0,int x1,int y1,int stride){im.validate();x0=std::clamp(x0,0,im.w);y0=std::clamp(y0,0,im.h);x1=x1<0?im.w:std::clamp(x1,0,im.w);y1=y1<0?im.h:std::clamp(y1,0,im.h);stride=std::max(1,stride);size_t n=0,c=0;for(int y=y0;y<y1;y+=stride)for(int x=x0;x<x1;x+=stride){n++;if(im.a[(size_t)y*im.w+x]>=.5f)c++;}return n?(double)c/n:1;}
bool isFlatArtwork(const Image&im){im.validate();size_t n=0;double m[3]={},q[3]={};for(size_t i=0;i<im.size();i+=3){double a=im.a[i];if(a<.6)continue;double c[3]={im.r[i]/a,im.g[i]/a,im.b[i]/a};for(int k=0;k<3;k++){m[k]+=c[k];q[k]+=c[k]*c[k];}n++;}if(n<16)return false;double sd=0;for(int k=0;k<3;k++)sd=std::max(sd,std::sqrt(std::max(0.0,q[k]/n-(m[k]/n)*(m[k]/n))));return sd<.08;}
Image liftDarkArtwork(const Image&src){src.validate();Image out=src;for(size_t i=0;i<src.size();i++){double a=src.a[i];if(a<=0)continue;double r=src.r[i]/a,g=src.g[i]/a,b=src.b[i]/a,v=std::max({r,g,b}),nv=1-v,nr=nv,ng=nv,nb=nv;if(v>=1e-3){double k=nv/v;nr=r*k;ng=g*k;nb=b*k;}out.r[i]=(float)(nr*a);out.g[i]=(float)(ng*a);out.b[i]=(float)(nb*a);}return out;}
void convertToInk(Image&im){im.validate();for(size_t i=0;i<im.size();i++){im.r[i]=im.a[i]-im.r[i];im.g[i]=im.a[i]-im.g[i];im.b[i]=im.a[i]-im.b[i];}}
void convertToShape(Image&im,bool norm){im.validate();if(norm){float mx=0;for(float a:im.a)mx=std::max(mx,a);if(mx>.02f&&mx<.98f){float k=1/mx;for(float&a:im.a)a=std::min(1.f,a*k);}}im.r=im.a;im.g=im.a;im.b=im.a;}
void matteDifference(Image&full,const Image&back){full.validate();back.validate();if(full.w!=back.w||full.h!=back.h)throw std::invalid_argument("matte dimensions mismatch");for(size_t i=0;i<full.size();i++){double f[3]={full.r[i],full.g[i],full.b[i]},b[3]={back.r[i],back.g[i],back.b[i]},a=0;for(int c=0;c<3;c++){double d=f[c]-b[c],ac=d>0?d/std::max(1e-4,1-b[c]):-d/std::max(1e-4,b[c]);a=std::max(a,ac);}a=std::clamp(a,0.0,1.0);if(a<1.0/1024)a=0;double v[3];for(int c=0;c<3;c++)v[c]=std::clamp(f[c]-b[c]*(1-a),0.0,a);full.r[i]=(float)v[0];full.g[i]=(float)v[1];full.b[i]=(float)v[2];full.a[i]=(float)a;}}
void keepSourceCoverage(Image&out,const Image&covered,const Image&src){out.validate();covered.validate();src.validate();if(out.w!=src.w||out.h!=src.h||covered.w!=src.w||covered.h!=src.h)throw std::invalid_argument("coverage dimensions mismatch");for(size_t i=0;i<out.size();i++){double a=src.a[i],k=1-a;if(a<=0)continue;out.r[i]=(float)(a*covered.r[i]+k*out.r[i]);out.g[i]=(float)(a*covered.g[i]+k*out.g[i]);out.b[i]=(float)(a*covered.b[i]+k*out.b[i]);out.a[i]=(float)(a+k*out.a[i]);}}
void finalizeOutput(Image&im,AlphaMode mode,bool opaque,bool allowHDR){im.validate();for(size_t i=0;i<im.size();i++){double r=std::max(0.f,im.r[i]),g=std::max(0.f,im.g[i]),b=std::max(0.f,im.b[i]),a;if(opaque||mode==AlphaMode::Opaque)a=1;else if(mode==AlphaMode::Expand)a=std::min(1.0,std::max({(double)im.a[i],std::min(1.0,r),std::min(1.0,g),std::min(1.0,b)}));else a=std::min(1.0,std::max(0.0,(double)im.a[i]));if(!allowHDR){r=std::min(r,a);g=std::min(g,a);b=std::min(b,a);}im.r[i]=(float)r;im.g[i]=(float)g;im.b[i]=(float)b;im.a[i]=(float)a;}}
void finalizeInkOutput(Image&im,AlphaMode mode,bool allowHDR){im.validate();for(size_t i=0;i<im.size();i++){double cap=mode==AlphaMode::Expand?1:std::clamp((double)im.a[i],0.0,1.0),dr=std::max(0.0,(double)im.r[i]),dg=std::max(0.0,(double)im.g[i]),db=std::max(0.0,(double)im.b[i]);if(!allowHDR){dr=std::min(dr,cap);dg=std::min(dg,cap);db=std::min(db,cap);}double a=std::max({dr,dg,db});if(!allowHDR)a=std::min(a,cap);im.r[i]=(float)(a-dr);im.g[i]=(float)(a-dg);im.b[i]=(float)(a-db);im.a[i]=(float)std::min(1.0,a);}}

namespace {
double sourceLightRatio(const Image&im){double n=0,lit=0;for(size_t i=0;i<im.size();i+=2){double a=im.a[i];if(a<.25)continue;double v=std::max({(double)im.r[i],(double)im.g[i],(double)im.b[i]})/a;n+=a;if(v>=.45)lit+=a;}return n?lit/n:1.0;}
void normalizeTextCoverage(Image&im){float mx=0;for(float a:im.a)mx=std::max(mx,a);if(mx>.02f&&mx<.98f){float k=1/mx;for(float&a:im.a)a=std::min(1.f,a*k);}}
}
Image renderWithPipeline(const Image&source,const Context&baseCtx,const RenderPipelineOptions&o,const EffectRenderCallback&render){
 source.validate();if(!render)throw std::invalid_argument("missing effect renderer");
 AlphaMode alpha=o.hasAlpha?o.alphaMode:AlphaMode::Opaque;if(o.hasAlpha&&alpha==AlphaMode::Auto)alpha=AlphaMode::Expand;
 SignalMode signal=o.signalMode;
 if(signal==SignalMode::Auto){
  if(!o.isText)signal=SignalMode::Color;
  else if(o.textShapeLight){signal=fillLuma(source)<.5&&alpha!=AlphaMode::Screen?SignalMode::Ink:SignalMode::Shape;}
  else if(o.textShape||o.textEmission)signal=SignalMode::Shape;
  else {const bool dark=fillLuma(source)<.5;signal=dark?(alpha==AlphaMode::Screen?SignalMode::Shape:SignalMode::Ink):SignalMode::Color;}
 }
 bool flatArtTextRoute=false;
 // The source pipeline uses a paired render over a 2% dark backdrop for
 // transparent colour artwork; this removes the effect's unrelated screen.
 constexpr float B=.02f;
 const bool adaptiveCandidate=o.hasAlpha&&alpha!=AlphaMode::Screen&&signal==SignalMode::Color;
 int x0=0,y0=0,x1=source.w,y1=source.h;
 if(baseCtx.frameW>0&&baseCtx.frameH>0){x0=std::clamp((int)std::floor((baseCtx.frameX-baseCtx.originX)*baseCtx.scale),0,source.w);y0=std::clamp((int)std::floor((baseCtx.frameY-baseCtx.originY)*baseCtx.scale),0,source.h);x1=std::clamp((int)std::ceil((baseCtx.frameX+baseCtx.frameW-baseCtx.originX)*baseCtx.scale),0,source.w);y1=std::clamp((int)std::ceil((baseCtx.frameY+baseCtx.frameH-baseCtx.originY)*baseCtx.scale),0,source.h);}
 const bool imageLayer=adaptiveCandidate&&alphaCoverage(source,x0,y0,x1,y1,2)>=.7;
 // Match the JS flat-art shortcut: it re-enters the ordinary shape route,
 // rather than rendering an opaque backdrop pair.
 if(adaptiveCandidate&&!imageLayer&&o.signalMode==SignalMode::Auto&&isFlatArtwork(source)){signal=SignalMode::Shape;flatArtTextRoute=true;}
 const bool adaptive=adaptiveCandidate&&signal==SignalMode::Color;
 if(adaptive){
  Image art=source;
  if(!imageLayer&&sourceLightRatio(source)<.5)art=liftDarkArtwork(source);
  flattenOver(art,{B,B,B});
  Context opaqueCtx=baseCtx;opaqueCtx.opaque=true;
  Image full=render(art,opaqueCtx);
  GrainOptions grain;grain.amount=o.rgbGrain/100.0;grain.size=o.rgbGrainSize;grain.color=o.rgbGrainColor/100.0;applyRgbGrain(full,opaqueCtx,grain);finalizeOutput(full,AlphaMode::Opaque,true);
  Image backdrop(source.w,source.h);backdrop.r.assign(source.size(),B);backdrop.g.assign(source.size(),B);backdrop.b.assign(source.size(),B);backdrop.a.assign(source.size(),1.f);
  Image back=render(backdrop,opaqueCtx);applyRgbGrain(back,opaqueCtx,grain);finalizeOutput(back,AlphaMode::Opaque,true);Image covered=full;matteDifference(full,back);
  if(imageLayer)keepSourceCoverage(full,covered,source);
  if(o.alphaMode==AlphaMode::Preserve){for(size_t i=0;i<full.size();i++){double cap=source.a[i],a=full.a[i];if(a>cap){double k=a>0?cap/a:0;full.r[i]=(float)(full.r[i]*k);full.g[i]=(float)(full.g[i]*k);full.b[i]=(float)(full.b[i]*k);full.a[i]=(float)cap;}}}
  if(o.mix<1)mixInto(full,source,std::clamp(o.mix,0.0,1.0));
  return full;
 }
 Image input=source;const bool ink=signal==SignalMode::Ink;
 if(ink)convertToInk(input);
 if(signal==SignalMode::Shape&&o.hasAlpha){if(o.isText||flatArtTextRoute)normalizeTextCoverage(input);for(size_t i=0;i<input.size();i++)input.r[i]=input.g[i]=input.b[i]=input.a[i];}
 bool opaque=!o.hasAlpha||alpha==AlphaMode::Opaque;
 if(alpha==AlphaMode::Screen){flattenOver(input,o.screenColor);opaque=true;}
 Context ctx=baseCtx;ctx.opaque=opaque;ctx.ink=ink;ctx.shapeSignal=o.hasAlpha&&signal==SignalMode::Shape;ctx.glow=ink?.35:1.0;
 if(ctx.shapeSignal&&(o.isText||flatArtTextRoute)&&o.textEmission&&o.textEmitter)o.textEmitter(input,ctx);
 Image out=render(input,ctx);
 if(o.mix<1)mixInto(out,input,std::clamp(o.mix,0.0,1.0));
 GrainOptions grain;grain.amount=o.rgbGrain/100.0;grain.size=o.rgbGrainSize;grain.color=o.rgbGrainColor/100.0;if(!ink)applyRgbGrain(out,ctx,grain);
 if(ink)finalizeInkOutput(out,alpha,o.allowHDR);
 else {if(alpha==AlphaMode::Preserve&&!opaque&&!o.geometric)out.a=input.a;finalizeOutput(out,alpha,opaque,o.allowHDR);}
 return out;
}
}
