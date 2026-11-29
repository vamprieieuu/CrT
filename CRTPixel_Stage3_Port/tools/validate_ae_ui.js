const fs=require('fs'),path=require('path');
const root=path.resolve(__dirname,'..');
const cat=JSON.parse(fs.readFileSync(path.join(root,'catalog/effects.catalog.json'),'utf8'));
const meta=fs.readFileSync(path.join(root,'src/ae/generated/ae_catalog.hpp'),'utf8');
const thumbs=fs.readFileSync(path.join(root,'src/ae/generated/fx_thumbnails.hpp'),'utf8');
let controls=0,options=0;
for(const e of cat.effects){
  if(!meta.includes('{"'+e.id+'","'+e.name+'"')) throw new Error(`Missing AE effect metadata: ${e.id}`);
  if(!thumbs.includes(`kImg_${e.id}`)) throw new Error(`Missing embedded thumbnail: ${e.id}`);
  const img=path.join(root,'assets/fx',`${e.id}.jpg`);if(!fs.existsSync(img))throw new Error(`Missing source thumbnail ${img}`);
  for(const s of e.sections)for(const c of s.controls){controls++;if(c.type==='select')options+=(c.options||[]).length;}
}
if(cat.effects.length!==50||controls!==1564||options!==432)throw new Error(`Unexpected source counts ${cat.effects.length}/${controls}/${options}`);
if(!meta.includes('kParamSlotCount=sizeof(kParamSlots)/sizeof(kParamSlots[0])'))throw new Error('Missing typed parameter slot registry');
if(!meta.includes('kEffectControls[]'))throw new Error('Missing per-effect control registry');
console.log(`AE UI assets OK: ${cat.effects.length} effects, ${controls} control instances, ${options} select options, all 50 JPEGs and embedded RGB buffers present.`);
