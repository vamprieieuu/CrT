'use strict';
const fs = require('fs');
const p = process.argv[2] || require('path').resolve(__dirname, '../catalog/effects.catalog.json');
const c = JSON.parse(fs.readFileSync(p, 'utf8'));
const ids = new Set(c.effects.map(e => e.id));
const unique = new Set(); let controls=0, sections=0;
for (const e of c.effects) { sections += e.sections.length; for (const s of e.sections) for (const x of s.controls) { controls++; unique.add(x.id); } }
const actual = {effects:ids.size,sections,controls,uniqueControlIds:unique.size};
const expected = {effects:50,sections:423,controls:1564,uniqueControlIds:181};
if (JSON.stringify(actual)!==JSON.stringify(expected)) throw new Error(`catalog mismatch: ${JSON.stringify(actual)}`);
console.log(`catalog OK: ${JSON.stringify(actual)}`);
