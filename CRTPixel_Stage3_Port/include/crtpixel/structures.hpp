#pragma once
#include "core.hpp"
namespace crtpixel {
struct GradientField { std::vector<float> gx, gy, magnitude, blurred; };
std::vector<float> distanceField(const std::vector<std::uint8_t>& on,int w,int h);
std::vector<float> signedDistanceField(const std::vector<float>& signal,int w,int h,float level=.5f);
GradientField imageGradient(const std::vector<float>& plane,int w,int h,double sigma);
int patternSamples(const Context& ctx,double featureSize);
float lineProfile(double phase,double width,double softness);
float lineAverage(double phase,double phaseDelta,double width,double softness);
std::vector<float> smearRows(const std::vector<float>& plane,int w,int h,double length,int direction);
std::vector<float> imageSignal(const Image& image);
double sourceAutoGain(const std::vector<float>& premultipliedLuma,const std::vector<float>& alpha,double target);
}
