#pragma once
#include "core.hpp"
namespace crtpixel {
enum class BandKind { Shift, Tear, Stretch, Duplicate, Dropout, Echo };
struct SignalOptions {
 double intensity=0.5,displace=0.5,tearAmount=0.2,tearFreq=0.3,fragSize=0.25,stretch=0.2,duplicate=0.1,interrupt=0.1,echo=0.1,variation=0.3;
 double wave=0,waveFreq=3,jitter=0,rgb=0,vDisplace=0,vFreq=3;
 double position=.5,spread=.5; int direction=0; // -1 left, 0 both, +1 right
 int region=0; // 0 everywhere, 1 band, 2 bursts
 bool echoAll=false,opaque=false;
};
struct SignalBand { double y0=0,y1=0,mag=0,kx=1,cx=0,ky=.3,src=0,dropKind=0,echoK=1,d=1; BandKind kind=BandKind::Shift; };
struct SignalField { std::vector<float> dx,kx,cx,sy,sep,drop,dropKind,echo,echoStep; std::vector<SignalBand> bands; };
SignalField buildSignalField(const Context&,int width,int height,const SignalOptions&);
Image warpSignal(const Image&,const Context&,const SignalField&,const SignalOptions&);
void applySignalDropouts(Image&,const Context&,const SignalField&);
Image applySignalEchoes(const Image&,const Context&,const SignalField&,int count,double step,double decay,int direction);
double signalReach(const SignalOptions&,int frameWidth,double unit);
}
