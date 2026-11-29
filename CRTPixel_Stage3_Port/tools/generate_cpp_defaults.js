#!/usr/bin/env node
'use strict';
// Generate a deterministic C++ header containing the original JS registry
// defaults for source-vs-native comparison and host adapter tests.
const fs=require('fs'),path=require('path');
const src=path.resolve(process.argv[2]||'');
const out=path.resolve(process.argv[3]||'tests/generated_source_defaults.hpp');
if(!fs.existsSync(path.join(src,'effects/index.js'))) throw new Error('Expected source root containing effects/index.js');
const registry=require(path.join(src,'effects/index.js'));
const q=s=>'"'+String(s).replace(/\\/g,'\\\\').replace(/"/g,'\\"').replace(/\n/g,'\\n')+'"';
let body='// Generated from original CRTPixel src/effects/index.js; do not hand edit.\n#pragma once\n#include "crtpixel/dispatcher.hpp"\nnamespace crtpixel {\ninline EffectParameters sourceDefaults(const std::string& id,bool opaque){ EffectParameters p;\n';
for(const e of registry.EFFECTS){
  for(const opaque of [true,false]){
    const vals=registry.defaults(e.id,{opaque});
    body+=`if(id==${q(e.id)} && opaque==${opaque?'true':'false'}) {\n`;
    for(const [k,v] of Object.entries(vals)){
      if(typeof v==='number' && Number.isFinite(v)) body+=`p.number[${q(k)}]=${Number(v).toPrecision(17)};\n`;
      else if(typeof v==='string') body+=`p.text[${q(k)}]=${q(v)};\n`;
      else if(typeof v==='boolean') body+=`p.number[${q(k)}]=${v?1:0};\n`;
    }
    body+='}\n';
  }
}
body+='return p;}\n}\n';
fs.mkdirSync(path.dirname(out),{recursive:true});fs.writeFileSync(out,body);
console.log(`Generated ${out} from ${registry.EFFECTS.length} effects (opaque + alpha defaults)`);
