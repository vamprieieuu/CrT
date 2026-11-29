#pragma once
#include "core.hpp"
#include "signal.hpp"
namespace crtpixel {
struct SignalUiOptions { double intensity=100,displace=50,tearAmount=20,tearFreq=30,fragSize=25,stretch=0,duplicate=0,interrupt=0,echo=0,jitter=0,wave=0,waveFreq=3,vDisplace=0,variation=30,rgb=0,position=50,spread=50; int direction=0,region=2; };
SignalOptions signalOptionsFromUi(const SignalUiOptions&);
struct PhosphorSignalOptions { std::string color="#FFFFFF"; double sourceColor=0,black=0,contrast=0,brightness=0,phosphorBright=100; };
struct PhosphorResult { Image image; std::vector<float> signal; };
PhosphorResult phosphorSignal(const Image&,bool shapeSignal,const PhosphorSignalOptions&);
std::vector<float> paletteLut(const std::vector<std::array<double,4>>& stops);
PhosphorResult paletteSignal(const Image&,bool shapeSignal,bool ink,const PhosphorSignalOptions&,double hue,const std::vector<float>& lut);
void applyTone(Image&,double contrast,double brightness,double black,double saturation);
}
