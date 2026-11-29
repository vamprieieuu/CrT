#include "crtpixel/effects/dither_family.hpp"
#include "crtpixel/core.hpp"
#include "crtpixel/structures.hpp"
#include "crtpixel/display.hpp"
#include "crtpixel/signal.hpp"
#include "crtpixel/overlays.hpp"
#include "crtpixel/effects_common.hpp"
#include "crtpixel/pipeline.hpp"
#include "crtpixel/dispatcher.hpp"
#include "crtpixel/effects/classic.hpp"
#include "crtpixel/effects/phosphor.hpp"
#include "crtpixel/effects/colorbloom.hpp"
#include "crtpixel/effects/interference.hpp"
#include "crtpixel/effects/extreme.hpp"
#include "crtpixel/effects/chroma.hpp"
#include "crtpixel/effects/neon.hpp"
#include "crtpixel/effects/scatter.hpp"
#include "crtpixel/effects/streak.hpp"
#include "crtpixel/effects/contour.hpp"
#include "crtpixel/effects/matrix.hpp"
#include "crtpixel/effects/rgbbloom.hpp"
#include "crtpixel/effects/reference.hpp"
#include "crtpixel/effects/bloom_family.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
#include <future>
using namespace crtpixel;
int main(){
  Image im(8,6); for(std::size_t i=0;i<im.size();++i){im.r[i]=.2f;im.g[i]=.4f;im.b[i]=.6f;im.a[i]=1.f;}
  auto l=luma(im); assert(l.size()==48 && std::abs(l[0]-.363f)<1e-5f);
  auto z=shiftPlane(im.r,8,6,0,0,false); assert(z==im.r);
  auto b=blur(im.r,8,6,2,2); assert(b.size()==im.size()); for(float v:b)assert(std::isfinite(v));
  ColorAdjust ca; ca.contrast=.15; ca.saturation=0.1; colorAdjust(im,ca);
  BloomOptions bo; bo.threshold=.1; bo.radius=3; bo.intensity=.5; auto dst=im; bloom(dst,im,bo);
  for(float v:dst.r)assert(std::isfinite(v)); for(float v:dst.g)assert(std::isfinite(v));
  spill(dst,.2); shoulder(dst,.85); finalize(dst);
  for(std::size_t i=0;i<dst.size();++i){assert(dst.a[i]>=0&&dst.a[i]<=1);assert(dst.r[i]>=0&&dst.r[i]<=1);}
  float px[4]={1,0,0,.5f}; Image rgba=fromInterleaved(px,1,1,4,1,true);
  assert(std::abs(rgba.r[0]-.5f)<1e-6f && std::abs(rgba.a[0]-.5f)<1e-6f);
  // 32-bpc path: alpha stays normalized while premultiplied RGB may exceed 1.
  Image hdr(1,1);hdr.a[0]=.5f;hdr.r[0]=2.25f;hdr.g[0]=1.4f;hdr.b[0]=.25f;finalizeOutput(hdr,AlphaMode::Preserve,false,true);assert(std::abs(hdr.a[0]-.5f)<1e-6f);assert(hdr.r[0]>2.f&&hdr.g[0]>1.f&&hdr.b[0]>=0.f);
  Image sdr(1,1);sdr.a[0]=.5f;sdr.r[0]=2.25f;sdr.g[0]=1.4f;sdr.b[0]=.25f;finalizeOutput(sdr,AlphaMode::Preserve,false,false);assert(sdr.r[0]<=sdr.a[0]&&sdr.g[0]<=sdr.a[0]);
  RenderPipelineOptions hdrPipe;hdrPipe.hasAlpha=false;hdrPipe.allowHDR=true;hdrPipe.mix=1;Image hdrSource(1,1);hdrSource.a[0]=1;hdrSource.r[0]=.4f;hdrSource.g[0]=.3f;hdrSource.b[0]=.2f;Context hdrCtx;auto hdrResult=renderWithPipeline(hdrSource,hdrCtx,hdrPipe,[](const Image&in,const Context&){Image out=in;out.r[0]=2.4f;out.g[0]=1.7f;return out;});assert(hdrResult.r[0]>2.f&&hdrResult.g[0]>1.f&&hdrResult.a[0]==1.f);
  std::vector<std::uint8_t> mask(48,0); mask[3*8+4]=1; auto dist=distanceField(mask,8,6); assert(std::abs(dist[3*8+4])<1e-6f && std::abs(dist[3*8+5]-1)<1e-6f);
  std::vector<float> sig(48,0); for(int y=1;y<5;++y)for(int x=2;x<6;++x)sig[y*8+x]=1; auto sd=signedDistanceField(sig,8,6); assert(sd[2*8+3]>0 && sd[0]<0);
  auto grad=imageGradient(sig,8,6,0); assert(grad.magnitude.size()==48); for(float v:grad.magnitude)assert(std::isfinite(v));
  auto smear=smearRows(sig,8,6,2,0); assert(smear.size()==48); for(float v:smear)assert(std::isfinite(v));
  Context cx; cx.unit=1; cx.scale=1;
  // Independent concurrent calls must not share mutable render scratch state (MFR core contract).
  auto renderConcurrent=[&](){Context tc=cx;tc.seed=0xF1234567u;effects::DitherOptions d;d.cell=2.2;d.bloom=35;return effects::renderDitherFamily(effects::DitherLook::SpectralBayer,im,tc,d);};
  auto futureA=std::async(std::launch::async,renderConcurrent);auto futureB=std::async(std::launch::async,renderConcurrent);auto concurrentA=futureA.get(),concurrentB=futureB.get();assert(concurrentA.r==concurrentB.r&&concurrentA.g==concurrentB.g&&concurrentA.b==concurrentB.b&&concurrentA.a==concurrentB.a);
  ScanlineOptions so; so.spacing=2; so.strength=.4; applyScanlines(im,cx,so);
  PhosphorOptions po; po.type="aperture"; po.strength=.2; applyPhosphorMask(im,cx,po);
  applyBeamSoftness(im,cx,.5,false); applyDiffuse(im,cx,.5,.25);
  CompositeOptions co; co.artifact=.2; co.bleed=.5; co.shift=.2; applyComposite(im,cx,co);
  LineStructureOptions lo; lo.strength=.25; lo.spacing=2; lo.density=.65; applyLineStructure(im,cx,lo,&sig);
  auto sg=imageSignal(im); assert(sg.size()==im.size()); auto gain=sourceAutoGain(sg,im.a,.8); assert(gain>=1&&gain<=3);
  SignalOptions sio; sio.intensity=.8; sio.displace=.7; sio.tearAmount=.5; sio.tearFreq=.9; sio.interrupt=.5; sio.echo=.5; sio.rgb=.4; sio.wave=.2; sio.jitter=.1;
  Context sc; sc.scale=1; sc.unit=1; sc.seed=1234;
  auto sf=buildSignalField(sc,8,6,sio); assert(sf.dx.size()==6 && sf.bands.size()>0);
  auto warped=warpSignal(im,sc,sf,sio); assert(warped.size()==im.size());
  for(float v:warped.r)assert(std::isfinite(v));
  applySignalDropouts(warped,sc,sf); auto echoed=applySignalEchoes(warped,sc,sf,2,2,.6,-1); assert(echoed.size()==im.size());
  auto dark=std::vector<float>(im.size(),.8f); HudOptions ho; ho.amount=.7; ho.cell=3; ho.density=1; auto hud=hudBlocks(sc,8,6,dark,ho); assert(hud.size()==im.size());
  PrismOptions pro; pro.amount=.2; pro.count=2; pro.length=3; prismFlares(im,sc,pro);
  GrainOptions go; go.amount=.35; go.size=1.2; go.chroma=.4; applyGrain(im,cx,go); go.color=.6; applyRgbGrain(im,cx,go);
  std::vector<float> rowWeights(im.h,.7f); applyStaticNoise(im,cx,.2,&rowWeights,true); applyUnevenBrightness(im,cx,.2);
  ScreenShapeOptions sho; sho.curvature=.25; sho.vignette=.3; applyScreenShape(im,cx,sho);
  SignalUiOptions uio; uio.intensity=75; uio.displace=65; auto converted=signalOptionsFromUi(uio); assert(std::abs(converted.intensity-.75)<1e-9);
  PhosphorSignalOptions pho; pho.color="#33AAFF"; pho.sourceColor=20; auto emitted=phosphorSignal(im,false,pho); assert(emitted.image.size()==im.size() && emitted.signal.size()==im.size());
  std::vector<std::array<double,4>> stops{{0,0,0,0},{.5,0,1,0},{1,1,1,1}}; auto lut=paletteLut(stops); assert(lut.size()==768); auto palette=paletteSignal(im,false,false,pho,0,lut); assert(palette.image.size()==im.size());
  applyTone(im,.1,.05,.02,.1); for(float v:im.r)assert(std::isfinite(v));
  assert(alphaCoverage(im)>=0 && alphaCoverage(im)<=1); auto lifted=liftDarkArtwork(im); auto flat=isFlatArtwork(im); (void)flat; Image ink=im; convertToInk(ink); finalizeInkOutput(ink,AlphaMode::Expand); auto shaped=im; convertToShape(shaped,true); Image back=im; matteDifference(back,im); Image cov=im; keepSourceCoverage(cov,im,im); finalizeOutput(cov,AlphaMode::Expand); auto resolved=resolveOutput(true,true,false,true,AlphaMode::Auto,SignalMode::Auto); assert(resolved.alphaMode==AlphaMode::Expand && resolved.signal==SignalMode::Shape); assert(fillLuma(lifted)>=0);
  // Full source/alpha orchestration: adaptive transparent artwork is rendered over and differenced against its matching backdrop.
  int pipelineCalls=0;RenderPipelineOptions pipeOpts;pipeOpts.hasAlpha=true;pipeOpts.alphaMode=AlphaMode::Auto;pipeOpts.signalMode=SignalMode::Color;
  Image rgbaLow=rgba;rgbaLow.a[0]=.4f;rgbaLow.r[0]=.4f;auto adaptiveOut=renderWithPipeline(rgbaLow,cx,pipeOpts,[&](const Image&in,const Context&pc){pipelineCalls++;assert(pc.opaque);return in;});assert(pipelineCalls==2);assert(adaptiveOut.size()==rgba.size());assert(std::abs(adaptiveOut.a[0]-.4f)<.015f);
  pipelineCalls=0;pipeOpts.isText=true;pipeOpts.textShape=true;pipeOpts.signalMode=SignalMode::Auto;
  auto shapeOut=renderWithPipeline(rgba,cx,pipeOpts,[&](const Image&in,const Context&pc){pipelineCalls++;assert(!pc.opaque);assert(std::abs(in.r[0]-in.a[0])<1e-6f);return in;});assert(pipelineCalls==1);assert(shapeOut.a[0]>.99f);
  pipelineCalls=0;pipeOpts.isText=false;pipeOpts.textShape=false;pipeOpts.signalMode=SignalMode::Color;pipeOpts.alphaMode=AlphaMode::Preserve;
  auto preserveOut=renderWithPipeline(rgba,cx,pipeOpts,[&](const Image&in,const Context&pc){pipelineCalls++;assert(pc.opaque);return in;});assert(pipelineCalls==2);assert(std::abs(preserveOut.a[0]-.5f)<1e-5f);
  Image darkArt(1,1);darkArt.a[0]=.4f;darkArt.r[0]=.04f;darkArt.g[0]=.02f;darkArt.b[0]=.008f;pipeOpts.alphaMode=AlphaMode::Auto;pipeOpts.signalMode=SignalMode::Color;pipeOpts.isText=false;pipeOpts.textShape=false;pipeOpts.textEmission=false;pipelineCalls=0;
  auto liftedPipeline=renderWithPipeline(darkArt,cx,pipeOpts,[&](const Image&in,const Context&pc){pipelineCalls++;assert(pc.opaque);if(pipelineCalls==1){assert(in.r[0]>.36f&&in.r[0]<.39f);assert(in.g[0]>.17f&&in.g[0]<.20f);}return in;});assert(pipelineCalls==2);assert(liftedPipeline.a[0]>=0&&liftedPipeline.a[0]<=1);
  Image flatLogo(32,32);flatLogo.a.assign(flatLogo.size(),0.f);for(int yy=8;yy<24;yy++)for(int xx=8;xx<24;xx++){size_t ii=(size_t)yy*32+xx;flatLogo.a[ii]=1;flatLogo.r[ii]=.2f;flatLogo.g[ii]=.6f;flatLogo.b[ii]=.9f;}pipelineCalls=0;pipeOpts.alphaMode=AlphaMode::Auto;pipeOpts.signalMode=SignalMode::Auto;pipeOpts.isText=false;pipeOpts.textShape=false;pipeOpts.textEmission=true;int emitterCalls=0;pipeOpts.textEmitter=[&](Image&,const Context&ec){emitterCalls++;assert(ec.shapeSignal);};
  auto flatRoute=renderWithPipeline(flatLogo,cx,pipeOpts,[&](const Image&in,const Context&pc){pipelineCalls++;assert(!pc.opaque);assert(std::abs(in.r[16*32+16]-1.f)<1e-6f);return in;});assert(pipelineCalls==1);assert(emitterCalls==1);assert(flatRoute.a[16*32+16]>.99f);

  effects::ClassicOptions classic; classic.bloom=10; classic.noise=5; classic.staticNoise=2; Context classicCtx; classicCtx.unit=1; classicCtx.scale=1; classicCtx.frameW=8; classicCtx.frameH=6; auto classicOut=effects::renderClassic(im,classicCtx,classic); assert(classicOut.size()==im.size()); assert(effects::classicMargin(classic,1)>0);
  effects::PhosphorDisplayOptions phosphor; phosphor.glow=12; phosphor.noise=3; phosphor.pattern=0; auto phosphorOut=effects::renderPhosphorDisplay(im,classicCtx,phosphor); assert(phosphorOut.size()==im.size()); assert(effects::phosphorDisplayMargin(phosphor,1)>0);
  effects::ColorBloomOptions cb; cb.bloom=12; cb.noise=4; auto cbOut=effects::renderColorBloom(im,classicCtx,cb); assert(cbOut.size()==im.size()); assert(effects::colorBloomMargin(cb,1)>0);
  effects::InterferenceOptions io; io.intensity=35; io.tearFreq=80; io.staticNoise=12; auto interference=effects::renderInterference(im,classicCtx,io); assert(interference.size()==im.size()); assert(effects::interferenceMargin(io,8,1)>0);
  effects::ExtremeOptions ex; ex.intensity=30; ex.echoCount=2; ex.glow=10; auto extreme=effects::renderExtreme(im,classicCtx,ex); assert(extreme.size()==im.size()); assert(effects::extremeMargin(ex,8,1)>0);
  effects::ChromaOptions ch; ch.offset=5; ch.echo=25; ch.defocus=45; ch.bleed=40; ch.fragments=18; ch.glow=10; Context chromaCtx=classicCtx; chromaCtx.seed=73; auto chromaOut=effects::renderChroma(im,chromaCtx,ch); assert(chromaOut.size()==im.size()); for(float v:chromaOut.r)assert(std::isfinite(v)); for(float v:chromaOut.a)assert(v>=0&&v<=1); assert(effects::chromaMargin(ch,1,8,6)>0);
  chromaCtx.opaque=true; auto opaqueChroma=effects::renderChroma(im,chromaCtx,ch); assert(opaqueChroma.size()==im.size()); for(float a:opaqueChroma.a)assert(std::abs(a-1.f)<1e-6f);
  effects::NeonOptions ne; ne.glow=12; ne.structure=30; ne.breakup=20; Context neonCtx=classicCtx; neonCtx.seed=991; auto neonOut=effects::renderNeon(im,neonCtx,ne); assert(neonOut.size()==im.size()); for(float v:neonOut.r)assert(std::isfinite(v)); assert(effects::neonMargin(ne,1)>0);
  neonCtx.opaque=false; auto neonAlpha=effects::renderNeon(rgba,neonCtx,ne); assert(neonAlpha.size()==rgba.size()); for(float v:neonAlpha.a)assert(v>=0&&v<=1);
  effects::ScatterOptions sox; sox.glow=10; sox.scatter=40; sox.contour=50; sox.frag=15; Context scatterCtx=classicCtx; scatterCtx.seed=211; auto scatterOut=effects::renderScatter(im,scatterCtx,sox); assert(scatterOut.size()==im.size()); for(float v:scatterOut.r)assert(std::isfinite(v)); assert(effects::scatterMargin(sox,1)>0);
  scatterCtx.opaque=false; auto scatterAlpha=effects::renderScatter(rgba,scatterCtx,sox); assert(scatterAlpha.size()==rgba.size()); for(float v:scatterAlpha.a)assert(v>=0&&v<=1);
  effects::StreakOptions sto; sto.streak=50; sto.echoes=35; sto.dotStrength=40; sto.bloom=12; Context streakCtx=classicCtx; streakCtx.seed=513; auto streakOut=effects::renderStreak(im,streakCtx,sto); assert(streakOut.size()==im.size()); for(float v:streakOut.r)assert(std::isfinite(v)); assert(effects::streakMargin(sto,1)>0);
  streakCtx.opaque=false; auto streakAlpha=effects::renderStreak(rgba,streakCtx,sto); assert(streakAlpha.size()==rgba.size()); for(float v:streakAlpha.a)assert(v>=0&&v<=1);
  effects::ContourOptions co2; co2.outer=35; co2.glow=12; co2.wave=20; Context contourCtx=classicCtx; contourCtx.seed=723; auto contourOut=effects::renderContour(im,contourCtx,co2); assert(contourOut.size()==im.size()); for(float v:contourOut.r)assert(std::isfinite(v)); assert(effects::contourMargin(co2,1)>0);
  contourCtx.opaque=false; auto contourAlpha=effects::renderContour(rgba,contourCtx,co2); assert(contourAlpha.size()==rgba.size()); for(float v:contourAlpha.a)assert(v>=0&&v<=1);
  effects::MatrixOptions mo; mo.cell=4; mo.pixelGlow=10; mo.bloom=8; Context matrixCtx=classicCtx; matrixCtx.seed=33; auto matrixOut=effects::renderMatrix(im,matrixCtx,mo); assert(matrixOut.size()==im.size()); for(float v:matrixOut.r)assert(std::isfinite(v)); assert(effects::matrixMargin(mo,1)>0);
  matrixCtx.opaque=false; auto matrixAlpha=effects::renderMatrix(rgba,matrixCtx,mo); assert(matrixAlpha.size()==rgba.size()); for(float v:matrixAlpha.a)assert(v>=0&&v<=1);
  effects::RgbBloomOptions rbo; rbo.pitch=3; rbo.glints=15; rbo.bloom=10; Context rgbCtx=classicCtx; rgbCtx.seed=119; auto rgbOut=effects::renderRgbBloom(im,rgbCtx,rbo); assert(rgbOut.size()==im.size()); for(float v:rgbOut.r)assert(std::isfinite(v)); assert(effects::rgbBloomMargin(rbo,1)>0);
  rgbCtx.opaque=false; auto rgbAlpha=effects::renderRgbBloom(rgba,rgbCtx,rbo); assert(rgbAlpha.size()==rgba.size()); for(float v:rgbAlpha.a)assert(v>=0&&v<=1);
  effects::ReferenceOptions ro; ro.glow=10; ro.halation=12; ro.structure=45; ro.echo=20; ro.intensity=25; ro.bands=20; Context refCtx=classicCtx; refCtx.seed=2026;
  for(auto look : {effects::ReferenceLook::RgbStrands,effects::ReferenceLook::RgbGlow,effects::ReferenceLook::CyanDots,effects::ReferenceLook::CyanContour,effects::ReferenceLook::AmberLines,effects::ReferenceLook::AmberRibbons,effects::ReferenceLook::SignalScan,effects::ReferenceLook::SignalBreak}) { auto out=effects::renderReference(look,im,refCtx,ro); assert(out.size()==im.size()); for(float v:out.r)assert(std::isfinite(v)); for(float v:out.a)assert(v>=0&&v<=1); assert(effects::referenceMargin(look,ro,refCtx)>=0); }
  refCtx.opaque=false; auto refAlpha=effects::renderReference(effects::ReferenceLook::SignalBreak,rgba,refCtx,ro); assert(refAlpha.size()==rgba.size()); for(float v:refAlpha.a)assert(v>=0&&v<=1);
  effects::BloomFamilyOptions bf; bf.bloom=25; bf.bloomRadius=2; bf.halation=20; bf.trail=15; bf.smear=20; bf.prism=25; Context bfCtx=classicCtx; bfCtx.seed=811;
  for(auto look : {effects::BloomLook::Prism,effects::BloomLook::Electric,effects::BloomLook::Arcade,effects::BloomLook::Thermal,effects::BloomLook::Acid,effects::BloomLook::Sunset,effects::BloomLook::SpectralEdge,effects::BloomLook::Halftone,effects::BloomLook::BeamTrails,effects::BloomLook::Dither}) { auto out=effects::renderBloomFamily(look,im,bfCtx,bf); assert(out.size()==im.size()); for(float v:out.r)assert(std::isfinite(v)); for(float v:out.a)assert(v>=0&&v<=1); assert(effects::bloomFamilyMargin(look,bf,bfCtx)>0); }
  effects::DitherOptions dopt; dopt.cell=2.2; dopt.bloom=18; dopt.bloomRadius=1.5; dopt.scan=10; dopt.noise=2; dopt.seed=91; Context dctx=classicCtx; dctx.seed=91;
  for(auto look : {effects::DitherLook::Triad,effects::DitherLook::SubpixelScatter,effects::DitherLook::ArcadeBayer,effects::DitherLook::Bloom,effects::DitherLook::Ember,effects::DitherLook::NeonHaze,effects::DitherLook::SpectralBayer,effects::DitherLook::EdgeSpark,effects::DitherLook::ChromaNoise,effects::DitherLook::Contour,effects::DitherLook::Ripple,effects::DitherLook::Topo,effects::DitherLook::Scanline,effects::DitherLook::Snow,effects::DitherLook::Interlace,effects::DitherLook::Lcd,effects::DitherLook::Hex,effects::DitherLook::OneBit,effects::DitherLook::Stipple,effects::DitherLook::Aurora}) { auto out=effects::renderDitherFamily(look,im,dctx,dopt); assert(out.size()==im.size()); for(float v:out.r)assert(std::isfinite(v)); for(float v:out.g)assert(std::isfinite(v)); for(float v:out.b)assert(std::isfinite(v)); for(float v:out.a)assert(v>=0&&v<=1); assert(effects::ditherFamilyMargin(look,dopt,dctx)>0); }
  dctx.opaque=false; auto ditherAlpha=effects::renderDitherFamily(effects::DitherLook::Aurora,rgba,dctx,dopt); assert(ditherAlpha.size()==rgba.size()); for(float v:ditherAlpha.a)assert(v>=0&&v<=1);
  Image ditherLarge(64,48); for(int yy=0;yy<ditherLarge.h;yy++)for(int xx=0;xx<ditherLarge.w;xx++){size_t ii=(size_t)yy*ditherLarge.w+xx;float v=(float)(.15+.8*(xx/(double)(ditherLarge.w-1))*(.35+.65*yy/(double)(ditherLarge.h-1)));ditherLarge.r[ii]=v;ditherLarge.g[ii]=v*.72f;ditherLarge.b[ii]=v*.48f;ditherLarge.a[ii]=1;}
  Context dlctx; dlctx.unit=1;dlctx.scale=1;dlctx.frameW=64;dlctx.frameH=48;dlctx.seed=119;
  for(auto look : {effects::DitherLook::Triad,effects::DitherLook::SubpixelScatter,effects::DitherLook::ArcadeBayer,effects::DitherLook::Bloom,effects::DitherLook::Ember,effects::DitherLook::NeonHaze,effects::DitherLook::SpectralBayer,effects::DitherLook::EdgeSpark,effects::DitherLook::ChromaNoise,effects::DitherLook::Contour,effects::DitherLook::Ripple,effects::DitherLook::Topo,effects::DitherLook::Scanline,effects::DitherLook::Snow,effects::DitherLook::Interlace,effects::DitherLook::Lcd,effects::DitherLook::Hex,effects::DitherLook::OneBit,effects::DitherLook::Stipple,effects::DitherLook::Aurora}) { auto out=effects::renderDitherFamily(look,ditherLarge,dlctx,dopt); assert(out.size()==ditherLarge.size()); for(float v:out.r)assert(std::isfinite(v));for(float v:out.g)assert(std::isfinite(v));for(float v:out.b)assert(std::isfinite(v)); }
  // Reduced-preview regression: the dither screen must integrate sub-pixel
  // coverage and keep all channels finite when one document pixel spans
  // several dither cells.
  Context previewDitherCtx=dctx; previewDitherCtx.scale=.25; previewDitherCtx.unit=1; previewDitherCtx.seed=119;
  for(auto look : {effects::DitherLook::Triad,effects::DitherLook::ArcadeBayer,effects::DitherLook::Bloom,effects::DitherLook::Hex,effects::DitherLook::Aurora}) {
    auto preview=effects::renderDitherFamily(look,ditherLarge,previewDitherCtx,dopt); assert(preview.size()==ditherLarge.size());
    for(float v:preview.r)assert(std::isfinite(v)); for(float v:preview.g)assert(std::isfinite(v)); for(float v:preview.b)assert(std::isfinite(v));
  }

  // Adversarial edge/fuzz matrix: tiny and odd dimensions, reduced/full/enlarged
  // preview scales, transparent and opaque inputs, and out-of-UI-range options.
  // This is a safety regression harness, not a JS pixel-parity fixture.
  const effects::DitherLook ditherLooks[]={effects::DitherLook::Triad,effects::DitherLook::SubpixelScatter,effects::DitherLook::ArcadeBayer,effects::DitherLook::Bloom,effects::DitherLook::Ember,effects::DitherLook::NeonHaze,effects::DitherLook::SpectralBayer,effects::DitherLook::EdgeSpark,effects::DitherLook::ChromaNoise,effects::DitherLook::Contour,effects::DitherLook::Ripple,effects::DitherLook::Topo,effects::DitherLook::Scanline,effects::DitherLook::Snow,effects::DitherLook::Interlace,effects::DitherLook::Lcd,effects::DitherLook::Hex,effects::DitherLook::OneBit,effects::DitherLook::Stipple,effects::DitherLook::Aurora};
  unsigned fuzz=0xC2719u; auto rnd=[&](){fuzz^=fuzz<<13;fuzz^=fuzz>>17;fuzz^=fuzz<<5;return (fuzz&0xFFFFFFu)/16777215.0;};
  const int dims[][2]={{1,1},{2,3},{7,5},{17,9},{31,2}}; const double scales[]={.125,.25,.5,1.0,1.75};
  for(int pass=0;pass<2;pass++)for(const auto& dim:dims){
    Image sampleImage(dim[0],dim[1]);
    for(size_t i=0;i<sampleImage.size();i++){float a=pass?1.f:(float)rnd();float rr=(float)rnd(),gg=(float)rnd(),bb=(float)rnd();sampleImage.a[i]=a;sampleImage.r[i]=rr*a;sampleImage.g[i]=gg*a;sampleImage.b[i]=bb*a;}
    for(double scale:scales){Context fc;fc.scale=scale;fc.unit=.65+rnd()*1.8;fc.originX=-12+rnd()*24;fc.originY=-9+rnd()*18;fc.frameX=fc.originX;fc.frameY=fc.originY;fc.frameW=dim[0]/scale;fc.frameH=dim[1]/scale;fc.seed=(unsigned)(rnd()*4294967295.0);fc.shapeSignal=(pass!=0);
      effects::DitherOptions fo;fo.cell=.05+rnd()*12;fo.amount=-20+rnd()*180;fo.secondary=-80+rnd()*260;fo.tertiary=-50+rnd()*200;fo.mask=-100+rnd()*300;fo.bloom=5+rnd()*120;fo.bloomRadius=.1+rnd()*3;fo.threshold=-50+rnd()*150;fo.scan=rnd()*100;fo.noise=rnd()*30;fo.stripe=-20+rnd()*140;fo.gap=-10+rnd()*70;fo.contrastD=-100+rnd()*300;fo.hue=-180+rnd()*360;fo.field=-100+rnd()*200;fo.dotSize=-30+rnd()*200;fo.angle=-360+rnd()*720;fo.steps=1+(int)(rnd()*14);fo.levels=1+(int)(rnd()*12);fo.paletteSteps=1+(int)(rnd()*12);fo.seed=(int)(rnd()*100000);fo.layerScale=50+rnd()*500;fo.wave=rnd()*150;fo.dotSize=20+rnd()*160;fo.scatter=rnd()*120;fo.haze=10+rnd()*100;fo.solid=rnd()*120;fo.offset=(int)(rnd()*6);fo.spectral=rnd()*120;fo.edge=rnd()*120;fo.interior=rnd()*120;fo.edgeWidth=.1+rnd()*8;fo.chromaOff=rnd()*120;fo.smooth=.1+rnd()*25;fo.ripple=rnd()*120;fo.bands=2+(int)(rnd()*8);fo.contours=rnd()*120;fo.dash=.2+rnd()*10;fo.jitter=rnd()*120;fo.bandsAmt=rnd()*120;fo.roll=rnd()*120;fo.cellFill=20+rnd()*120;fo.bias=-80+rnd()*160;
      for(auto look:ditherLooks){auto fuzzOut=effects::renderDitherFamily(look,sampleImage,fc,fo);assert(fuzzOut.size()==sampleImage.size());for(size_t i=0;i<fuzzOut.size();i++){assert(std::isfinite(fuzzOut.r[i])&&std::isfinite(fuzzOut.g[i])&&std::isfinite(fuzzOut.b[i])&&std::isfinite(fuzzOut.a[i]));assert(fuzzOut.a[i]>=0&&fuzzOut.a[i]<=1);}}
    }
  }

  // All fifty public render entry points also run against tiny/odd buffers
  // at non-1x scales and both alpha modes. This catches edge indexing and
  // assumptions about a minimum image dimension across every family.
  auto assertFiniteImage=[](const Image&v){assert(v.size()==(size_t)v.w*v.h);for(size_t i=0;i<v.size();i++){assert(std::isfinite(v.r[i])&&std::isfinite(v.g[i])&&std::isfinite(v.b[i])&&std::isfinite(v.a[i]));assert(v.a[i]>=0&&v.a[i]<=1);}};
  for(int pass=0;pass<2;pass++)for(const auto& dims2 : {std::pair<int,int>{1,1},std::pair<int,int>{3,5}})for(double sca : {.25,1.5}){
    Image tiny(dims2.first,dims2.second);for(size_t i=0;i<tiny.size();i++){float aa=pass?1.f:(float)rnd();tiny.a[i]=aa;tiny.r[i]=(float)rnd()*aa;tiny.g[i]=(float)rnd()*aa;tiny.b[i]=(float)rnd()*aa;}
    Context tc;tc.unit=.9;tc.scale=sca;tc.seed=(unsigned)(rnd()*100000);tc.frameW=tiny.w/sca;tc.frameH=tiny.h/sca;tc.opaque=pass!=0;
    assertFiniteImage(effects::renderClassic(tiny,tc,classic));assertFiniteImage(effects::renderPhosphorDisplay(tiny,tc,phosphor));assertFiniteImage(effects::renderColorBloom(tiny,tc,cb));assertFiniteImage(effects::renderInterference(tiny,tc,io));assertFiniteImage(effects::renderExtreme(tiny,tc,ex));assertFiniteImage(effects::renderChroma(tiny,tc,ch));assertFiniteImage(effects::renderNeon(tiny,tc,ne));assertFiniteImage(effects::renderScatter(tiny,tc,sox));assertFiniteImage(effects::renderStreak(tiny,tc,sto));assertFiniteImage(effects::renderContour(tiny,tc,co2));assertFiniteImage(effects::renderMatrix(tiny,tc,mo));assertFiniteImage(effects::renderRgbBloom(tiny,tc,rbo));
    for(auto look:{effects::ReferenceLook::RgbStrands,effects::ReferenceLook::RgbGlow,effects::ReferenceLook::CyanDots,effects::ReferenceLook::CyanContour,effects::ReferenceLook::AmberLines,effects::ReferenceLook::AmberRibbons,effects::ReferenceLook::SignalScan,effects::ReferenceLook::SignalBreak})assertFiniteImage(effects::renderReference(look,tiny,tc,ro));
    for(auto look:{effects::BloomLook::Prism,effects::BloomLook::Electric,effects::BloomLook::Arcade,effects::BloomLook::Thermal,effects::BloomLook::Acid,effects::BloomLook::Sunset,effects::BloomLook::SpectralEdge,effects::BloomLook::Halftone,effects::BloomLook::BeamTrails,effects::BloomLook::Dither})assertFiniteImage(effects::renderBloomFamily(look,tiny,tc,bf));
    for(auto look:ditherLooks)assertFiniteImage(effects::renderDitherFamily(look,tiny,tc,dopt));
  }

  // Stable registry-ID dispatcher: every original effect ID must be callable
  // through the same native boundary used by host adapters.
  assert(effectIds().size()==50);
  EffectParameters ep; ep.number["seed"]=713; ep.number["mix"]=100;
  Context dispatchCtx; dispatchCtx.seed=713; dispatchCtx.frameW=im.w; dispatchCtx.frameH=im.h;
  for(const auto& id:effectIds()) { auto out=renderEffect(id,im,dispatchCtx,ep); assertFiniteImage(out); }
  ep.number["cell"]=3.25; ep.number["bloom"]=42; ep.number["threshold"]=17;
  for(const auto& id:effectIds()) { auto out=renderEffect(id,im,dispatchCtx,ep); assertFiniteImage(out); }
  bool rejected=false; try { (void)renderEffect("not-an-effect",im,dispatchCtx,ep); } catch(const std::invalid_argument&) { rejected=true; } assert(rejected);

  std::cout<<"CRTPixel core/structure/display/signal/overlay/common/classic/phosphor/colorbloom/interference/extreme/chroma/neon/scatter/streak/contour/matrix/rgbbloom/reference-family/bloom-family/dither-family tests passed\n";
}
