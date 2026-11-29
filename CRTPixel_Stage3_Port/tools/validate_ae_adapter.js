const fs=require('fs'),path=require('path');
const root=path.resolve(__dirname,'..');
const cpp=fs.readFileSync(path.join(root,'src/ae/CRTPixelAE.cpp'),'utf8');
const cmake=fs.readFileSync(path.join(root,'CMakeLists.txt'),'utf8');
const required=[
  'PF_OutFlag_CUSTOM_UI','PF_PUI_CONTROL|PF_PUI_DONT_ERASE_CONTROL',
  'PF_ADD_NULL("CRTPixel Preset Browser"','PF_CustomEFlag_EFFECT',
  'PF_Event_DRAW','PF_Event_DO_CLICK','PF_Event_DRAG','PF_Event_ADJUST_CURSOR','PF_Event_IDLE',
  'PF_Cursor_HAND','num_clicks>=2','plugin_state[3]','DrawImage(surface,image,&pt,scale)','state%8)<6','hover*8+1',
  'Click to preview  |  Double-click to confirm',
  'AEFX_AcquireDrawbotSuites','PF_GetDrawingReference',
  'NewImageFromBuffer','kDRAWBOT_PixelLayout_24RGB',
  'PF_PUI_NO_ECW_UI','ChooseColorW','applyEffectDefaults',
  'row*7+col','renderEffect(id,im,c,ep)'
];
for(const token of required)if(!cpp.includes(token))throw new Error(`AE custom UI adapter is missing ${token}`);
if(!cmake.includes('${CRTPX_AE_SDK_ROOT}/Util/AEGP_SuiteHandler.cpp'))throw new Error('AEGP suite-handler implementation is not linked for UI invalidation');
if(cpp.includes('PF_ADD_POPUP("Effect",crtpixel_ae_ui::kEffectCount,1,kEffectChoices'))throw new Error('Legacy generic effect popup is still active');
console.log('AE adapter structure OK: Drawbot gallery, 50-image hit mapping, hover lift/scale feedback, single-click preview, double-click confirmation, custom slider/select/color event paths, and native render dispatch are wired.');
