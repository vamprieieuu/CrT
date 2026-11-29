#pragma once
#include <cstdint>
#include <vector>
#include <array>
#include <string>
#include <stdexcept>

namespace crtpixel {
struct Image {
  int w=0,h=0;
  std::vector<float> r,g,b,a; // planar, premultiplied alpha; RGB may exceed 1 until final output
  Image()=default; Image(int width,int height);
  std::size_t size() const noexcept { return r.size(); }
  void validate() const;
};
struct Context { double scale=1.0, originX=0.0, originY=0.0, unit=1.0; std::uint32_t seed=1; double frameX=0.0,frameY=0.0,frameW=0.0,frameH=0.0; double glow=1.0; bool opaque=false,shapeSignal=false,ink=false; };
struct ColorAdjust { double contrast=0,brightness=0,black=0,saturation=0,temperature=0,gain=1,pivot=.45; };
struct BloomOptions {
  double threshold=.5,knee=.25,radius=8,intensity=1,tintMix=0;
  std::array<double,3> tint{1,1,1};
  std::array<double,3> channelSpread{1,1,1};
  std::vector<double> radii{.3,1.0,2.6},weights{.5,.35,.25};
  bool alphaFromGlow=false;
};
float clamp(float v,float lo,float hi) noexcept;
float smoothstep(float e0,float e1,float x) noexcept;
std::uint32_t mulberryNext(std::uint32_t &state) noexcept;
double hash2(int x,int y,std::uint32_t seed) noexcept;
double valueNoise(double x,double y,std::uint32_t seed) noexcept;
double fbm1(double x,std::uint32_t seed) noexcept;
std::array<float,3> hexToRgb(const std::string& hex) noexcept;
Image fromInterleaved(const float* data,int w,int h,int comps,float maxValue,bool hasAlpha);
void toInterleaved(const Image& im,float* out,int comps,float maxValue);
Image pad(const Image& im,int left,int top,int right,int bottom);
void flattenOver(Image& im,const std::array<float,3>& rgb);
std::vector<float> luma(const Image& im);
float sample(const std::vector<float>& p,int w,int h,double x,double y,bool zeroOutside);
std::vector<float> shiftSample(const std::vector<float>& p,int w,int h,double dx,double dy,bool zeroOutside);
std::vector<int> boxSizes(double sigma);
void blurDirect(std::vector<float>& plane,int w,int h,double sx,double sy);
std::vector<float> blur(const std::vector<float>& plane,int w,int h,double sx,double sy);
void colorAdjust(Image& im,const ColorAdjust& o);
std::vector<float> shiftPlane(const std::vector<float>& p,int w,int h,double dx,double dy,bool zeroOutside);
std::vector<float> scalePlane(const std::vector<float>& p,int w,int h,double k,bool zeroOutside);
std::array<std::vector<float>,3> bloomBright(const Image& src,const BloomOptions& o);
std::vector<float> bloomSpread(const std::vector<float>& plane,int w,int h,const BloomOptions& o,int channel);
void bloomApply(Image& im,const std::array<std::vector<float>,3>& add,const BloomOptions& o);
void bloom(Image& dst,const Image& src,const BloomOptions& o);
void spill(Image& im,double amount);
void shoulder(Image& im,double start);
void mixInto(Image& dst,const Image& src,double t);
void finalize(Image& im); // final output only: clamp RGB and alpha to [0,1]
}
