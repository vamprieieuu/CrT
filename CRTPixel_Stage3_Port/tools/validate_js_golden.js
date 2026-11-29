#!/usr/bin/env node
'use strict';
const fs=require('fs'),path=require('path'),crypto=require('crypto');
const dir=path.resolve(process.argv[2]||'tests/golden_js'),m=JSON.parse(fs.readFileSync(path.join(dir,'manifest.json'),'utf8'));
if(m.format!=='CRTPXG01'||m.width<1||m.height<1)throw new Error('Invalid JS golden manifest');
const expectedBytes=16+m.width*m.height*16,seen=new Set();
for(const c of m.cases){if(!['opaque','alpha'].includes(c.mode))throw new Error(`Bad case mode ${c.mode}`);if(seen.has(c.id+'|'+c.mode))throw new Error(`Duplicate case ${c.id}/${c.mode}`);seen.add(c.id+'|'+c.mode);const p=path.join(dir,c.file),b=fs.readFileSync(p);if(b.length!==expectedBytes||b.toString('ascii',0,8)!=='CRTPXG01'||b.readUInt32LE(8)!==m.width||b.readUInt32LE(12)!==m.height)throw new Error(`Invalid fixture ${c.file}`);const hash=crypto.createHash('sha256').update(b).digest('hex');if(hash!==c.sha256)throw new Error(`SHA-256 mismatch: ${c.file}`);for(let o=16;o<b.length;o+=4)if(!Number.isFinite(b.readFloatLE(o)))throw new Error(`Non-finite pixel: ${c.file}`);}
const ids=new Set(m.cases.map(c=>c.id));if(seen.size!==100||ids.size!==50)throw new Error(`Expected 50 effects x 2 modes; found ${ids.size} effects / ${seen.size} cases`);
console.log(`Validated ${seen.size} JS reference frames for ${ids.size} effects (${m.width}x${m.height}, opaque + alpha)`);
