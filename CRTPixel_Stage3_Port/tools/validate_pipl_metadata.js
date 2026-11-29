'use strict';
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const pipl = fs.readFileSync(path.join(root, 'src/ae/CRTPixel_PiPL.r'), 'utf8');
const cpp = fs.readFileSync(path.join(root, 'src/ae/CRTPixelAE.cpp'), 'utf8');
const slotsHeader = fs.readFileSync(path.join(root, 'src/ae/generated/ae_catalog.hpp'), 'utf8');
const checks = [];
function check(ok, label) {
  checks.push([!!ok, label]);
}
check(/Name\s*\{\s*"CrT"\s*\}/.test(pipl), 'PiPL display name is exactly CrT');
check(/Category\s*\{\s*"CrT"\s*\}/.test(pipl), 'PiPL category is exactly CrT');
check(/AE_Effect_Match_Name\s*\{\s*"CrT"\s*\}/.test(pipl), 'PiPL match name is exactly CrT');
check(!/CRTPixel Native|CRTPixel Preset Browser/.test(cpp + pipl), 'old effect identity is absent from AE entry and PiPL');
const versionMatch = pipl.match(/AE_Effect_Version\s*\{\s*(\d+)\s*\}/);
const major = Number((cpp.match(/#define CRTPX_MAJOR\s+(\d+)/) || [])[1]);
const minor = Number((cpp.match(/#define CRTPX_MINOR\s+(\d+)/) || [])[1]);
const bug = Number((cpp.match(/#define CRTPX_BUG\s+(\d+)/) || [])[1]);
const build = Number((cpp.match(/#define CRTPX_BUILD\s+(\d+)/) || [])[1]);
const stage = 0; // PF_Stage_DEVELOP in the supplied AE SDK.
const packed = ((major & 0x7) << 19) | ((minor & 0xf) << 15) | ((bug & 0xf) << 11) | ((stage & 0x3) << 9) | (build & 0x1ff);
check(!!versionMatch && Number(versionMatch[1]) === packed, 'PiPL AE_Effect_Version matches PF_VERSION(1.1.0, DEVELOP, build 2)');
check(/AE_PiPL_Version\s*\{\s*2\s*,\s*0\s*\}/.test(pipl), 'PiPL resource format version remains 2.0');
const slotBlock = slotsHeader.match(/kParamSlots\[\]\s*=\s*\{([\s\S]*?)\n\};/);
const slotCount = slotBlock ? (slotBlock[1].match(/^\s*\{/gm) || []).length : 0;
check(slotCount > 0, 'generated AE parameter slot table is present');
check(/P_COUNT\s*=\s*P_CTRL_BASE\s*\+\s*crtpixel_ae_ui::kParamSlotCount/.test(cpp), 'P_COUNT is derived from the generated slot count');
check(/static_assert\(P_COUNT\s*==\s*3\s*\+\s*crtpixel_ae_ui::kParamSlotCount/.test(cpp), 'compile-time parameter array count contract is present');
check(/A_long\s+registeredParams\s*=\s*in_data->num_params/.test(cpp), 'ParamsSetup starts with AE implicit primary-layer parameter count');
const paramsStart = cpp.indexOf('static PF_Err ParamsSetup(');
const paramsEnd = cpp.indexOf('// ---- Drawbot custom panel', paramsStart);
const paramsSetup = paramsStart >= 0 && paramsEnd > paramsStart ? cpp.slice(paramsStart, paramsEnd) : '';
check(paramsSetup.length > 0 && !/\bPF_ADD_LAYER\s*\(/.test(paramsSetup), 'ParamsSetup does not register a duplicate explicit Input layer');
check(/\+\+registeredParams/.test(cpp) && /out->num_params\s*=\s*registeredParams/.test(cpp), 'ParamsSetup counts explicit parameters on top of AE implicit parameter and reports exact total');
check(/registeredParams\s*!=\s*P_COUNT/.test(cpp), 'ParamsSetup rejects an internal parameter-count mismatch');
let failed = false;
for (const [ok, label] of checks) {
  console.log((ok ? 'PASS ' : 'FAIL ') + label);
  if (!ok) failed = true;
}
console.log('REGISTERED_PARAMETER_COUNT=' + (slotCount + 3));
if (failed) process.exit(1);
