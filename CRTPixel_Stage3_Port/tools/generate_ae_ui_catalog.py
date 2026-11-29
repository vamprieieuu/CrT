import json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
cat=json.loads((root/'catalog/effects.catalog.json').read_text(encoding='utf-8'))
p=root/'src/ae/generated/ae_catalog.hpp'
keys=[]
for e in cat['effects']:
 for sec in e['sections']:
  for c in sec['controls']:
   k=(c['id'],c['type'])
   if k not in keys:keys.append(k)
ki={k:i for i,k in enumerate(keys)}
occ={k:[c for e in cat['effects'] for sec in e['sections'] for c in sec['controls'] if (c['id'],c['type'])==k] for k in keys}
def select_def(c):
 return next((i for i,o in enumerate(c.get('options',[])) if o[0]==c.get('def')),0)
with p.open('w',encoding='utf-8',newline='\n') as f:
 f.write('#pragma once\n#include <cstdint>\nnamespace crtpixel_ae_ui {\nenum class ControlType : uint8_t { Slider, Select, Color };\n')
 f.write('struct ParamSlot { const char* id; ControlType type; double minv,maxv,step,defv; const char* colorDefault; };\nstatic const ParamSlot kParamSlots[] = {\n')
 for id,typ in keys:
  cs=occ[(id,typ)]
  if typ=='slider':mn=min(float(c.get('min',0)) for c in cs);mx=max(float(c.get('max',100)) for c in cs);st=min(float(c.get('step',1)) for c in cs);de=float(cs[0].get('def',mn));col=''
  elif typ=='select':mn=0;mx=max(len(c.get('options',[]))-1 for c in cs);st=1;de=select_def(cs[0]);col=''
  else:mn=0;mx=255;st=1;de=0;col=cs[0].get('def','#000000')
  tt={'slider':'Slider','select':'Select','color':'Color'}[typ]
  f.write(f'{{"{id}",ControlType::{tt},{mn:.8g},{mx:.8g},{st:.8g},{de:.8g},"{col}"}},\n')
 f.write('};\nstatic constexpr int kParamSlotCount=sizeof(kParamSlots)/sizeof(kParamSlots[0]);\nstruct Option { const char* key; const char* label; };\n')
 opt=[]
 for e in cat['effects']:
  for sec in e['sections']:
   for c in sec['controls']:
    if c['type']=='select':opt.extend(c.get('options',[]))
 f.write('static const Option kOptions[] = {\n')
 for k,l in opt:f.write(f'{{"{k}","{l.replace(chr(34),chr(39))}"}},\n')
 f.write('};\nstruct EffectControl { int slot; const char* id; const char* label; const char* section; ControlType type; double minv,maxv,defv,step; const char* unit; int optStart,optCount; const char* colorDefault; };\n')
 effctrl=[];effinfo=[];optoff=0
 for e in cat['effects']:
  start=len(effctrl)
  for sec in e['sections']:
   for c in sec['controls']:
    opts=c.get('options',[]);os0=optoff;optoff+=len(opts)
    typ=c['type']
    if typ=='slider':mn=float(c.get('min',0));mx=float(c.get('max',100));de=float(c.get('def',0));st=float(c.get('step',1))
    elif typ=='select':mn=0;mx=max(0,len(opts)-1);de=select_def(c);st=1
    else:mn=0;mx=255;de=0;st=1
    effctrl.append((ki[(c['id'],typ)],c['id'],c['label'],sec['title'],typ,mn,mx,de,st,c.get('unit',''),os0,len(opts),c.get('def','') if typ=='color' else ''))
  effinfo.append((e['id'],e['name'],start,len(effctrl)-start))
 f.write('static const EffectControl kEffectControls[] = {\n')
 for sl,id,label,sec,typ,mn,mx,de,st,unit,os0,oc,col in effctrl:
  tt={'slider':'Slider','select':'Select','color':'Color'}[typ]
  f.write(f'{{{sl},"{id}","{label}","{sec}",ControlType::{tt},{mn:.8g},{mx:.8g},{de:.8g},{st:.8g},"{unit}",{os0},{oc},"{col}"}},\n')
 f.write('};\nstruct EffectInfo { const char* id; const char* name; int start,count; };\nstatic const EffectInfo kEffects[] = {\n')
 for id,name,st,ct in effinfo:f.write(f'{{"{id}","{name}",{st},{ct}}},\n')
 f.write('};\nstatic constexpr int kEffectCount=sizeof(kEffects)/sizeof(kEffects[0]);\n')
 choices='|'.join(e['name'].replace('"',"'") for e in cat['effects'])
 f.write('static const char kEffectChoices[] = "'+choices+'";\n')
 f.write('}\n')
print(f'generated {len(keys)} unique typed params, {len(effctrl)} control instances, {len(opt)} select options')
