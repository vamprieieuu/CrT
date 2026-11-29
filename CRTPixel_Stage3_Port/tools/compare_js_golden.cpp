#include "crtpixel/dispatcher.hpp"
#include "crtpixel/pipeline.hpp"
#include "generated_source_defaults.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace crtpixel;
static Image makeInput(bool alpha){constexpr int W=24,H=18;Image im(W,H);for(int y=0;y<H;y++)for(int x=0;x<W;x++){size_t i=(size_t)y*W+x;float a=alpha?std::clamp(((x*7+y*11)%19)/18.f,0.f,1.f):1.f;double v=.12+.82*(x/(double)(W-1))*(.3+.7*y/(double)(H-1));im.a[i]=a;im.r[i]=(float)(v*a);im.g[i]=(float)(v*.71*a);im.b[i]=(float)(v*.43*a);}return im;}
static Image readFixture(const std::filesystem::path&p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("missing fixture: "+p.string());std::array<char,16> h{};f.read(h.data(),h.size());if(!f||std::string(h.data(),8)!="CRTPXG01")throw std::runtime_error("bad fixture header");auto rd=[&](int off){return (uint32_t)(uint8_t)h[off]|((uint32_t)(uint8_t)h[off+1]<<8)|((uint32_t)(uint8_t)h[off+2]<<16)|((uint32_t)(uint8_t)h[off+3]<<24);};int w=(int)rd(8),hh=(int)rd(12);Image im(w,hh);for(size_t i=0;i<im.size();i++){float *v[4]={&im.r[i],&im.g[i],&im.b[i],&im.a[i]};for(auto q:v){std::array<unsigned char,4>b{};f.read((char*)b.data(),4);if(!f)throw std::runtime_error("truncated fixture");uint32_t bits=(uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);std::memcpy(q,&bits,4);}}return im;}
static std::array<float,3> hexColor(const std::string&s){if(s.size()!=7||s[0]!='#')return{.02f,.031f,.039f};auto cv=[&](int p){return (float)std::stoi(s.substr(p,2),nullptr,16)/255.f;};return{cv(1),cv(3),cv(5)};}
int main(int argc,char**argv){try{if(argc<3){std::cerr<<"usage: compare_js_golden <fixture-dir> <csv-output>\n";return 2;}std::filesystem::path dir=argv[1];std::ofstream csv(argv[2]);if(!csv)throw std::runtime_error("cannot create report");csv<<"effect,mode,mae,rmse,max_abs,compared_values\n";constexpr int W=24,H=18;for(const auto&id:effectIds())for(bool opaque:{true,false}){const std::string mode=opaque?"opaque":"alpha";auto p=sourceDefaults(id,opaque);p.number["seed"]=713;Image src=makeInput(!opaque);Context ctx;ctx.seed=713;ctx.scale=1;ctx.unit=std::sqrt((double)W*H)/1000.0;ctx.frameW=W;ctx.frameH=H;RenderPipelineOptions po;po.hasAlpha=!opaque;po.alphaMode=AlphaMode::Auto;auto am=p.getText("alphaMode","auto");if(am=="preserve")po.alphaMode=AlphaMode::Preserve;else if(am=="expand")po.alphaMode=AlphaMode::Expand;else if(am=="screen")po.alphaMode=AlphaMode::Screen;else po.alphaMode=AlphaMode::Auto;auto sm=p.getText("textSignal","auto");if(sm=="shape")po.signalMode=SignalMode::Shape;else if(sm=="color")po.signalMode=SignalMode::Color;else if(sm=="ink")po.signalMode=SignalMode::Ink;else po.signalMode=SignalMode::Auto;po.mix=std::clamp(p.get("mix",100)/100.0,0.0,1.0);po.rgbGrain=p.get("rgbGrain",0);po.rgbGrainSize=p.get("rgbGrainSize",.8);po.rgbGrainColor=p.get("rgbGrainColor",35);po.screenColor=hexColor(p.getText("screenColor","#05080a"));auto actual=renderWithPipeline(src,ctx,po,[&](const Image&in,const Context&c){return renderEffect(id,in,c,p);});auto expected=readFixture(dir/(id+"-"+mode+".crtpix"));double sum=0,sum2=0,mx=0;size_t n=0;if(actual.size()!=expected.size())throw std::runtime_error("fixture dimensions mismatch");for(size_t i=0;i<actual.size();i++)for(int c=0;c<4;c++){float a=c==0?actual.r[i]:c==1?actual.g[i]:c==2?actual.b[i]:actual.a[i];float b=c==0?expected.r[i]:c==1?expected.g[i]:c==2?expected.b[i]:expected.a[i];double d=std::abs((double)a-b);sum+=d;sum2+=d*d;mx=std::max(mx,d);n++;}csv<<id<<','<<mode<<','<<std::setprecision(10)<<sum/n<<','<<std::sqrt(sum2/n)<<','<<mx<<','<<n<<'\n';}csv.close();std::cout<<"Compared "<<effectIds().size()*2<<" source JS fixtures; report: "<<argv[2]<<"\n";return 0;}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
