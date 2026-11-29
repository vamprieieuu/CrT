#pragma once
#include "../core.hpp"
namespace crtpixel::effects {
struct MatrixOptions {
 std::string pattern="triad";
 double cell=10,dotSize=90,response=55,gap=0,brightness=18,contrast=18,black=4,saturation=26,colorVar=12;
 double pixelGlow=85,bloom=50,bloomRadius=12,softness=40,scan=0,vignette=0;
};
double matrixMargin(const MatrixOptions&,double unit);
Image renderMatrix(const Image&,const Context&,const MatrixOptions&);
}
