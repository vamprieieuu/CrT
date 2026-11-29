'use strict';
const fs = require('fs');
const path = require('path');
const source = process.argv[2] || path.resolve(__dirname, '../../CRTPixel_Source/src/effects/index.js');
const output = process.argv[3] || path.resolve(__dirname, '../catalog/effects.catalog.json');
const registry = require(source);
const effects = registry.EFFECTS.map(e => ({
  id: e.id, name: e.name, tagline: e.tagline,
  textEmission: e.textEmission || null, textShape: e.textShape || null,
  textEnergy: e.textEnergy == null ? null : e.textEnergy,
  geometric: !!e.geometric, inkDensity: e.inkDensity == null ? null : e.inkDensity,
  defaultsVersion: e.defaultsVersion || 1,
  sections: registry.sectionsOf(e.id),
  defaults: registry.defaults(e.id, {}),
  photoDefaults: e.photoDefaults || {}, artDefaults: e.artDefaults || {}
}));
const ids = new Set();
const uniqueControls = new Set();
let controlInstances = 0, sectionInstances = 0;
for (const e of effects) {
  if (ids.has(e.id)) throw new Error(`duplicate effect id: ${e.id}`);
  ids.add(e.id);
  sectionInstances += e.sections.length;
  for (const section of e.sections) for (const control of section.controls) {
    controlInstances++; uniqueControls.add(control.id);
  }
}
if (effects.length !== 50) throw new Error(`expected 50 effects, got ${effects.length}`);
const catalog = {schemaVersion:1,source:'src/effects/index.js runtime registry',effectCount:effects.length,sectionInstances,controlInstances,uniqueControlIds:uniqueControls.size,effects};
fs.writeFileSync(output, JSON.stringify(catalog,null,2)+'\n');
console.log(JSON.stringify({output,effectCount:effects.length,sectionInstances,controlInstances,uniqueControlIds:uniqueControls.size},null,2));
