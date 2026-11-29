#pragma once
#include "core.hpp"
namespace crtpixel {
struct HudOptions { double amount=0,cell=12,density=.5; int seed=1; };
struct PrismOptions { double amount=0,length=80; int count=4,seed=1; };
std::vector<float> hudBlocks(const Context&,int width,int height,const std::vector<float>& dark,const HudOptions&);
void prismFlares(Image&,const Context&,const PrismOptions&);
}
