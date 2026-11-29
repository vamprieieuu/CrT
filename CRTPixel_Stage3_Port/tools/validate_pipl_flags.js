'use strict';
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..');
const pipl = fs.readFileSync(path.join(root, 'src/ae/CRTPixel_PiPL.r'), 'utf8');
const cpp = fs.readFileSync(path.join(root, 'src/ae/CRTPixelAE.cpp'), 'utf8');
const checks = [
  [/AE_Effect_Global_OutFlags\s*\{\s*0x02008000\s*\}/, 'PiPL must advertise DEEP_COLOR_AWARE and CUSTOM_UI'],
  [/AE_Effect_Global_OutFlags_2\s*\{\s*0x08001400\s*\}/, 'PiPL must advertise SMART_RENDER, FLOAT_COLOR_AWARE and THREADED_RENDERING'],
  [/PF_OutFlag_DEEP_COLOR_AWARE\s*\|\s*PF_OutFlag_CUSTOM_UI/, 'GlobalSetup flags must match PiPL OutFlags'],
  [/PF_OutFlag2_SUPPORTS_THREADED_RENDERING\s*\|\s*PF_OutFlag2_SUPPORTS_SMART_RENDER\s*\|\s*PF_OutFlag2_FLOAT_COLOR_AWARE/, 'GlobalSetup OutFlags2 must match PiPL OutFlags2'],
];
let failed = false;
for (const [re, label] of checks) {
  const source = label.startsWith('GlobalSetup') ? cpp : pipl;
  const ok = re.test(source);
  console.log(`${ok ? 'PASS' : 'FAIL'} ${label}`);
  failed ||= !ok;
}
if (failed) process.exit(1);
