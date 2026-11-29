#!/usr/bin/env node
'use strict';
// Generate deterministic reference renders from the original CRTPixel JS engine.
// Usage: node tools/generate_js_golden.js <original-src-root> <output-dir>
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const src = path.resolve(process.argv[2] || '');
const outDir = path.resolve(process.argv[3] || 'tests/golden_js');
if (!fs.existsSync(path.join(src, 'engine/pipeline.js'))) throw new Error('Expected original source root containing engine/pipeline.js');
const pipeline = require(path.join(src, 'engine/pipeline.js'));
const image = require(path.join(src, 'engine/image.js'));
const registry = require(path.join(src, 'effects/index.js'));
const W = 24, H = 18, SEED = 713;
function makeInput(alpha) {
  const im = image.create(W, H);
  for (let y=0;y<H;y++) for (let x=0;x<W;x++) {
    const i=y*W+x, a=alpha ? Math.max(0,Math.min(1,((x*7+y*11)%19)/18)) : 1;
    const v=.12+.82*(x/(W-1))*(.3+.7*y/(H-1));
    im.a[i]=a; im.r[i]=v*a; im.g[i]=v*.71*a; im.b[i]=v*.43*a;
  }
  return im;
}
function writeFixture(file, im) {
  const header=Buffer.alloc(16); header.write('CRTPXG01',0,'ascii'); header.writeUInt32LE(im.w,8); header.writeUInt32LE(im.h,12);
  const body=Buffer.alloc(im.w*im.h*16); let off=0;
  for(let i=0;i<im.w*im.h;i++) for(const c of ['r','g','b','a']) { body.writeFloatLE(im[c][i],off);off+=4; }
  const data=Buffer.concat([header,body]);fs.writeFileSync(file,data);return crypto.createHash('sha256').update(data).digest('hex');
}
(async()=>{
  fs.mkdirSync(outDir,{recursive:true});
  const ids=registry.EFFECTS.map(e=>e.id), manifest={format:'CRTPXG01',width:W,height:H,seed:SEED,source:'CRTPixel original CommonJS renderer',cases:[]};
  for(const id of ids) for(const mode of ['opaque','alpha']) {
    const hasAlpha=mode==='alpha', params=registry.defaults(id,{opaque:!hasAlpha});params.seed=SEED;
    const input=makeInput(hasAlpha);
    const opts={hasAlpha,isText:false,docW:W,docH:H,s:1,ox:0,oy:0,frame:{x:0,y:0,w:W,h:H}};
    const rendered=await pipeline.render(id,input,params,opts);
    const name=`${id}-${mode}.crtpix`;const hash=writeFixture(path.join(outDir,name),rendered);
    manifest.cases.push({id,mode,file:name,sha256:hash});
    process.stdout.write(`${id} ${mode}\n`);
  }
  fs.writeFileSync(path.join(outDir,'manifest.json'),JSON.stringify(manifest,null,2)+'\n');
  process.stdout.write(`Wrote ${manifest.cases.length} fixtures for ${ids.length} effects\n`);
})().catch(e=>{console.error(e.stack||e);process.exit(1);});
