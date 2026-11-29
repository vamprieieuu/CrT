#pragma once
#include "core.hpp"
#include <functional>
namespace crtpixel {
enum class AlphaMode { Auto, Preserve, Expand, Screen, Opaque };
enum class SignalMode { Auto, Shape, Color, Ink };
struct RenderResolve { AlphaMode alphaMode=AlphaMode::Auto; SignalMode signal=SignalMode::Color; };
RenderResolve resolveOutput(bool hasAlpha,bool isText,bool textEmission,bool textShape,AlphaMode alphaMode,SignalMode signalMode);
double fillLuma(const Image&);
double alphaCoverage(const Image&,int x0=0,int y0=0,int x1=-1,int y1=-1,int stride=2);
bool isFlatArtwork(const Image&);
Image liftDarkArtwork(const Image&);
void convertToInk(Image&);
void convertToShape(Image&,bool normalizeAlpha);
void matteDifference(Image& full,const Image& backdrop);
void keepSourceCoverage(Image& output,const Image& covered,const Image& source);
void finalizeOutput(Image&,AlphaMode,bool opaque=false,bool allowHDR=false);
void finalizeInkOutput(Image&,AlphaMode,bool allowHDR=false);

// Native equivalent of the JS pipeline's source/alpha routing. The callback
// is the effect-specific renderer; this layer owns source conversion,
// adaptive backdrop matting, coverage preservation, mix and final alpha.
struct RenderPipelineOptions {
  bool hasAlpha=false, isText=false, textEmission=false, textShape=false;
  bool allowHDR=false; // preserve >1 RGB in 32-bpc float output; alpha remains [0,1]
  bool textShapeLight=false, geometric=false;
  AlphaMode alphaMode=AlphaMode::Auto;
  SignalMode signalMode=SignalMode::Auto;
  double mix=1.0;
  double rgbGrain=0.0,rgbGrainSize=0.8,rgbGrainColor=35.0;
  std::array<float,3> screenColor{0.02f,0.031f,0.039f};
  std::function<void(Image&,const Context&)> textEmitter;
};
using EffectRenderCallback = std::function<Image(const Image&,const Context&)>;
Image renderWithPipeline(const Image&,const Context&,const RenderPipelineOptions&,const EffectRenderCallback&);

}
