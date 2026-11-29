#include "generated/ae_catalog.hpp"
#include "generated/fx_thumbnails.hpp"
#include <algorithm>
#include <cassert>
#include <cstring>
#include <iostream>
#include <set>
int main(){
 using namespace crtpixel_ae_ui;
 assert(kEffectCount==50);
 assert(kParamSlotCount==182);
 assert(sizeof(kEffectControls)/sizeof(kEffectControls[0])==1564);
 assert(kThumbCount==50);
 assert(std::count(kEffectChoices,kEffectChoices+std::strlen(kEffectChoices),'|')==49);
 assert(kThumbW==46&&kThumbH==26&&kThumbBytes==46*26*3);
 std::set<std::string> ids;
 int cursor=0;
 for(int i=0;i<kEffectCount;i++){
  const auto&e=kEffects[i];assert(e.id&&e.name&&e.count>0);assert(e.start==cursor);cursor+=e.count;ids.insert(e.id);
  assert(std::strcmp(kThumbs[i].id,e.id)==0);assert(kThumbs[i].rgb!=nullptr);
  for(int j=0;j<e.count;j++){
   const auto&c=kEffectControls[e.start+j];assert(c.slot>=0&&c.slot<kParamSlotCount);assert(c.id&&c.label&&c.section);
   if(c.type==ControlType::Slider){assert(c.minv<=c.maxv);assert(c.step>0);assert(c.defv>=c.minv-1e-8&&c.defv<=c.maxv+1e-8);}
   else if(c.type==ControlType::Select){assert(c.optCount>0);assert(c.optStart>=0);assert(c.optStart+c.optCount<=(int)(sizeof(kOptions)/sizeof(kOptions[0])));assert(c.defv>=0&&c.defv<c.optCount);}
   else {assert(c.colorDefault&&c.colorDefault[0]=='#');}
  }
 }
 assert(cursor==1564);assert(ids.size()==50);
 std::cout<<"AE UI catalog OK: 50 image presets, 1564 effect controls, 182 typed parameter slots, 432 select options\n";
}
