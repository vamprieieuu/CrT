#if defined(_WIN32) && !defined(NOMINMAX)
#define NOMINMAX
#endif

#include "AEConfig.h"
#include "entry.h"
#include "AE_Effect.h"
#include "AE_EffectPixelFormat.h"
#include "AE_EffectUI.h"
#include "AE_Macros.h"
#include "AE_EffectSuitesHelper.h"
#include "AEGP_SuiteHandler.h"
#include "AEFX_SuiteHelper.h"
#include "Param_Utils.h"
#include "adobesdk/DrawbotSuite.h"
#include "crtpixel/dispatcher.hpp"
#include "crtpixel/pipeline.hpp"
#include "generated_source_defaults.hpp"
#include "generated/ae_catalog.hpp"
#include "generated/fx_thumbnails.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <sstream>
#include <iomanip>
#include <limits>
#include <new>
#include <stdexcept>
#include <type_traits>
#ifdef AE_OS_WIN
#include <windows.h>
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif
#include <commdlg.h>
#endif

// Adobe's deprecated AEGP_SuiteHandler intentionally leaves this policy hook
// to the plug-in. Keep it explicit so the SDK helper links and fails safely.
void AEGP_SuiteHandler::MissingSuiteError() const {
    throw std::runtime_error("CrT: required After Effects suite is unavailable");
}

#define CRTPX_MAJOR 1
#define CRTPX_MINOR 1
#define CRTPX_BUG 0
#define CRTPX_STAGE PF_Stage_DEVELOP
#define CRTPX_BUILD 2
#define CRTPX_NAME "CrT"

enum { P_INPUT=0, P_EFFECT, P_GALLERY, P_CTRL_BASE, P_COUNT=P_CTRL_BASE+crtpixel_ae_ui::kParamSlotCount };
static_assert(P_CTRL_BASE == 3, "The three fixed AE parameters must occupy indices 0..2.");
static_assert(P_COUNT == 3 + crtpixel_ae_ui::kParamSlotCount, "AE parameter array size must include every registered slot.");
enum { ID_EFFECT=1, ID_GALLERY=2, ID_CTRL_BASE=1000 };


static int slotParam(int slot) { return P_CTRL_BASE + slot; }
static double clampd(double v,double a,double b){return std::max(a,std::min(b,v));}
static int selectedEffect(PF_ParamDef* params[]) { return std::clamp((int)params[P_EFFECT]->u.pd.value-1,0,crtpixel_ae_ui::kEffectCount-1); }
static unsigned int parseHex(const char* s) { if(!s)return 0; if(*s=='#')++s; unsigned int v=0; std::sscanf(s,"%x",&v); return v&0xffffff; }
static void applyEffectDefaults(PF_ParamDef* params[],int effectIndex) {
 const auto& e=crtpixel_ae_ui::kEffects[effectIndex];
 for(int i=0;i<e.count;i++) {
  const auto& c=crtpixel_ae_ui::kEffectControls[e.start+i]; auto* p=params[slotParam(c.slot)];
  if(c.type==crtpixel_ae_ui::ControlType::Color) {
   // Preserve the source's exact per-effect hexadecimal defaults.
   const auto rgb=parseHex(c.colorDefault);
   p->u.cd.value.red=(A_u_char)((rgb>>16)&255); p->u.cd.value.green=(A_u_char)((rgb>>8)&255); p->u.cd.value.blue=(A_u_char)(rgb&255); p->u.cd.value.alpha=255;
  } else { p->u.fs_d.value=c.defv; }
  p->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;
 }
 params[P_EFFECT]->u.pd.value=effectIndex+1; params[P_EFFECT]->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;
}

static PF_Err addHiddenFloat(PF_InData* in_data,PF_ParamDef& d,const char* name,double mn,double mx,double defv,A_long id) {
 AEFX_CLR_STRUCT(d); d.param_type=PF_Param_FLOAT_SLIDER; d.flags=0; d.ui_flags=PF_PUI_NO_ECW_UI; PF_STRNNCPY(d.name,name,sizeof(d.name));
 d.u.fs_d.valid_min=mn; d.u.fs_d.valid_max=mx; d.u.fs_d.slider_min=mn; d.u.fs_d.slider_max=mx; d.u.fs_d.value=defv; d.u.fs_d.dephault=(PF_FpShort)defv; d.u.fs_d.precision=PF_Precision_TENTHS; d.u.fs_d.display_flags=0; d.u.fs_d.curve_tolerance=AEFX_AUDIO_DEFAULT_CURVE_TOLERANCE; d.uu.id=id;
 return PF_ADD_PARAM(in_data,-1,&d);
}
static PF_Err addHiddenColor(PF_InData* in_data,PF_ParamDef& d,const char* name,const char* colorDefault,A_long id) {
 AEFX_CLR_STRUCT(d); d.param_type=PF_Param_COLOR; d.ui_flags=PF_PUI_NO_ECW_UI; PF_STRNNCPY(d.name,name,sizeof(d.name)); unsigned int rgb=parseHex(colorDefault); d.u.cd.value.red=(A_u_char)((rgb>>16)&255);d.u.cd.value.green=(A_u_char)((rgb>>8)&255);d.u.cd.value.blue=(A_u_char)(rgb&255);d.u.cd.value.alpha=255;d.u.cd.dephault=d.u.cd.value;d.uu.id=id;return PF_ADD_PARAM(in_data,-1,&d);
}
static PF_Err About(PF_OutData*out){std::snprintf(out->return_msg,sizeof(out->return_msg),"CrT %d.%d\r50 looks - Photoshop-style preset browser and custom controls",CRTPX_MAJOR,CRTPX_MINOR);return PF_Err_NONE;}
static PF_Err GlobalSetup(PF_InData*in,PF_OutData*out){
 out->my_version=PF_VERSION(CRTPX_MAJOR,CRTPX_MINOR,CRTPX_BUG,CRTPX_STAGE,CRTPX_BUILD);
 out->out_flags=PF_OutFlag_DEEP_COLOR_AWARE|PF_OutFlag_CUSTOM_UI;
 out->out_flags2=PF_OutFlag2_SUPPORTS_THREADED_RENDERING|PF_OutFlag2_SUPPORTS_SMART_RENDER|PF_OutFlag2_FLOAT_COLOR_AWARE;
 // The capability flags alone are not sufficient for the modern pixel-format
 // negotiation path. Explicitly register every CPU format implemented by both
 // Legacy Render and Smart Render, otherwise AE can report "Unsupported Pixel Format".
 void* suitePtr=nullptr;
 PF_Err err=AEFX_AcquireSuite(in,out,kPFPixelFormatSuite,kPFPixelFormatSuiteVersion2,nullptr,&suitePtr);
 if(err)return err;
 auto* pixelFormats=static_cast<PF_PixelFormatSuite2*>(suitePtr);
 err=pixelFormats->PF_AddSupportedPixelFormat(in->effect_ref,PF_PixelFormat_ARGB32);
 if(!err)err=pixelFormats->PF_AddSupportedPixelFormat(in->effect_ref,PF_PixelFormat_ARGB64);
 if(!err)err=pixelFormats->PF_AddSupportedPixelFormat(in->effect_ref,PF_PixelFormat_ARGB128);
 PF_Err releaseErr=AEFX_ReleaseSuite(in,out,kPFPixelFormatSuite,kPFPixelFormatSuiteVersion2,nullptr);
 return err?err:releaseErr;
}
static PF_Err ParamsSetup(PF_InData* in_data, PF_OutData* out) {
 // AE supplies the primary input layer implicitly at index 0. Its count is
 // already present in in_data->num_params and MUST be included in out->num_params.
 // Do not register a second explicit Input layer: that shifts every later
 // parameter index and makes the host's add_param call count disagree.
 A_long registeredParams = in_data->num_params;
 PF_ParamDef def;
 AEFX_CLR_STRUCT(def);
 def.ui_flags = PF_PUI_INVISIBLE;
 PF_ADD_POPUP("Effect", crtpixel_ae_ui::kEffectCount, 1, crtpixel_ae_ui::kEffectChoices, ID_EFFECT);
 ++registeredParams;
 AEFX_CLR_STRUCT(def);
 def.flags = PF_ParamFlag_SUPERVISE;
 def.ui_flags = PF_PUI_CONTROL | PF_PUI_DONT_ERASE_CONTROL;
 def.ui_width = 360;
 def.ui_height = 740;
 PF_ADD_NULL("CrT Preset Browser", ID_GALLERY);
 ++registeredParams;
 PF_Err err = PF_Err_NONE;
 PF_ParamDef d;
 for (int i = 0; i < crtpixel_ae_ui::kParamSlotCount; ++i) {
  const auto& slot = crtpixel_ae_ui::kParamSlots[i];
  if (slot.type == crtpixel_ae_ui::ControlType::Color) {
   err = addHiddenColor(in_data, d, slot.id, slot.colorDefault, ID_CTRL_BASE + i);
  } else {
   double mn = slot.minv, mx = slot.maxv;
   if (slot.type == crtpixel_ae_ui::ControlType::Select) { mn = 0; mx = std::max(0.0, slot.maxv); }
   err = addHiddenFloat(in_data, d, slot.id, mn, mx, slot.defv, ID_CTRL_BASE + i);
  }
  if (err) return err;
  ++registeredParams;
 }
 if (registeredParams != P_COUNT) return PF_Err_INTERNAL_STRUCT_DAMAGED;
 out->num_params = registeredParams;
 PF_CustomUIInfo ci;
 AEFX_CLR_STRUCT(ci);
 ci.events = PF_CustomEFlag_EFFECT;
 ci.comp_ui_width = ci.comp_ui_height = 0;
 ci.layer_ui_width = ci.layer_ui_height = 0;
 ci.preview_ui_width = ci.preview_ui_height = 0;
 if (!in_data->inter.register_ui) return PF_Err_BAD_CALLBACK_PARAM;
 return (*(in_data->inter.register_ui))(in_data->effect_ref, &ci);
}

// ---- Drawbot custom panel -------------------------------------------------
static PF_Err fillRect(DRAWBOT_Suites& s,DRAWBOT_SupplierRef supplier,DRAWBOT_SurfaceRef surface,float x,float y,float w,float h,float r,float g,float b,float a=1.f) {
 DRAWBOT_ColorRGBA c{r,g,b,a}; DRAWBOT_BrushRef brush=nullptr; DRAWBOT_PathRef path=nullptr; DRAWBOT_RectF32 rect{x+.5f,y+.5f,w,h};
 SPErr e=s.supplier_suiteP->NewBrush(supplier,&c,&brush); if(e)return (PF_Err)e;
 e=s.supplier_suiteP->NewPath(supplier,&path); if(!e)e=s.path_suiteP->AddRect(path,&rect); if(!e)e=s.surface_suiteP->FillPath(surface,brush,path,kDRAWBOT_FillType_Default);
 if(path)s.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)path); if(brush)s.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)brush); return (PF_Err)e;
}
static PF_Err drawText(DRAWBOT_Suites& s,DRAWBOT_SupplierRef supplier,DRAWBOT_SurfaceRef surface,DRAWBOT_FontRef font,const char* text,float x,float y,float r,float g,float b,float a=1.f) {
 std::array<DRAWBOT_UTF16Char,256> u{};size_t n=0;for(const unsigned char* p=(const unsigned char*)text;*p&&n+1<u.size();p++)u[n++]=(DRAWBOT_UTF16Char)*p;
 DRAWBOT_ColorRGBA c{r,g,b,a}; DRAWBOT_BrushRef brush=nullptr; SPErr e=s.supplier_suiteP->NewBrush(supplier,&c,&brush); if(e)return (PF_Err)e;
 DRAWBOT_PointF32 origin{x,y}; e=s.surface_suiteP->DrawString(surface,brush,font,u.data(),&origin,kDRAWBOT_TextAlignment_Default,kDRAWBOT_TextTruncation_End,0.f);
 s.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)brush);return (PF_Err)e;
}
static std::string valueText(PF_ParamDef* p,const crtpixel_ae_ui::EffectControl& c) {
 if(c.type==crtpixel_ae_ui::ControlType::Color){char b[16];std::snprintf(b,sizeof(b),"#%02X%02X%02X",p->u.cd.value.red,p->u.cd.value.green,p->u.cd.value.blue);return b;}
 if(c.type==crtpixel_ae_ui::ControlType::Select){int n=(int)std::lround(p->u.fs_d.value);if(n<0)n=0;if(n>=c.optCount)n=c.optCount-1;return n>=0?crtpixel_ae_ui::kOptions[c.optStart+n].label:"-";}
 std::ostringstream o;o<<std::fixed<<std::setprecision(c.step<1?1:0)<<p->u.fs_d.value;if(c.unit&&*c.unit)o<<c.unit;return o.str();
}
static void invalidateCustomUI(PF_InData* in,PF_EventExtra* ev) {
 try {
  AEGP_SuiteHandler suites(in->pica_basicP);
  auto* app=suites.AppSuite4();
  if(app){PF_Rect inval(ev->effect_win.current_frame);(void)app->PF_InvalidateRect(ev->contextH,&inval);}
 } catch (...) {
  // UI invalidation is best-effort; never allow a suite exception across AE's C ABI.
 }
}
static PF_Err DrawPanel(PF_InData* in,PF_OutData* out,PF_ParamDef* params[],PF_EventExtra* ev) {
 if(!ev->contextH)return PF_Err_NONE;
 PF_Err err=PF_Err_NONE; bool drawbotAcquired=false; DRAWBOT_Suites s{}; DRAWBOT_DrawRef drawing=nullptr; DRAWBOT_SurfaceRef surface=nullptr; DRAWBOT_SupplierRef supplier=nullptr; DRAWBOT_FontRef font=nullptr;
 err=AEFX_AcquireDrawbotSuites(in,out,&s); if(!err)drawbotAcquired=true;
 PF_EffectCustomUISuite1* ui=nullptr; ERR(AEFX_AcquireSuite(in,out,kPFEffectCustomUISuite,kPFEffectCustomUISuiteVersion1,nullptr,(void**)&ui));
 if(!err&&ui){ERR((*ui->PF_GetDrawingReference)(ev->contextH,&drawing));AEFX_ReleaseSuite(in,out,kPFEffectCustomUISuite,kPFEffectCustomUISuiteVersion1,nullptr);}
 if(!err)ERR(s.drawbot_suiteP->GetSupplier(drawing,&supplier)); if(!err)ERR(s.drawbot_suiteP->GetSurface(drawing,&surface));
 float ox=(float)ev->effect_win.current_frame.left,oy=(float)ev->effect_win.current_frame.top;
 float fs=10.f; if(!err)ERR(s.supplier_suiteP->NewDefaultFont(supplier,fs,&font));
 if(!err&&ev->effect_win.area==PF_EA_CONTROL){
  fillRect(s,supplier,surface,ox,oy,360,740,.055f,.065f,.08f,1.f);
  fillRect(s,supplier,surface,ox,oy,360,27,.09f,.12f,.15f,1.f);
  drawText(s,supplier,surface,font,"CrT  /  50 CRT STYLES",ox+10,oy+18,.35f,.92f,.90f);
  const int hoverState=(int)(*ev->contextH)->plugin_state[3];const int hoverIndex=hoverState<0?-1:hoverState/8;
  if(hoverIndex>=0&&hoverIndex<crtpixel_ae_ui::kEffectCount)drawText(s,supplier,surface,font,crtpixel_ae_ui::kEffects[hoverIndex].name,ox+245,oy+18,.76f,.88f,.88f);
  auto* context=*ev->contextH; int selected=selectedEffect(params);
  for(int ei=0;ei<crtpixel_ae_ui::kEffectCount;ei++){
   int col=ei%7,row=ei/7;float x=ox+1+col*51,y=oy+30+row*36;bool active=ei==selected;const int hoverState=(int)context->plugin_state[3];const int hoverIndex=hoverState<0?-1:hoverState/8;const float hoverT=hoverState<0?0.f:std::clamp((float)(hoverState%8)/6.f,0.f,1.f);bool hovered=ei==hoverIndex;bool confirmed=ei==(int)context->plugin_state[0];
   fillRect(s,supplier,surface,x,y,50,35,active?(confirmed?.17f:.13f):.075f,active?(confirmed?.43f:.31f):.095f,active?(confirmed?.39f:.30f):.12f,1.f);
   if(hovered){fillRect(s,supplier,surface,x+3,y+29,44,5,0.f,0.f,0.f,.48f*hoverT);fillRect(s,supplier,surface,x+1,y+1,48,33,.20f,.34f,.36f,.42f*hoverT);}
   DRAWBOT_ImageRef image=nullptr;const auto& thumb=crtpixel_ae_ui::kThumbs[ei];
   if(!s.supplier_suiteP->NewImageFromBuffer(supplier,crtpixel_ae_ui::kThumbW,crtpixel_ae_ui::kThumbH,crtpixel_ae_ui::kThumbW*3,kDRAWBOT_PixelLayout_24RGB,thumb.rgb,&image)){
    const float scale=1.f+.10f*hoverT;DRAWBOT_PointF32 pt{x+2+(46.f-46.f*scale)*.5f,y+2-2.5f*hoverT+(26.f-26.f*scale)*.5f};s.surface_suiteP->DrawImage(surface,image,&pt,scale);s.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)image);
   }
   if(confirmed)fillRect(s,supplier,surface,x+2,y+32,46,2,.30f,.95f,.82f,1.f);
  }
  fillRect(s,supplier,surface,ox+4,oy+322,352,1,.18f,.24f,.27f,1.f);
  const auto& ef=crtpixel_ae_ui::kEffects[selected];int scroll=(int)context->plugin_state[1];int maxScroll=std::max(0,ef.count-10);scroll=std::clamp(scroll,0,maxScroll);
  drawText(s,supplier,surface,font,ef.name,ox+8,oy+348,.32f,.91f,.87f);
  drawText(s,supplier,surface,font,"UP",ox+294,oy+348,.68f,.84f,.86f);drawText(s,supplier,surface,font,"DOWN",ox+326,oy+348,.68f,.84f,.86f);
  for(int row=0;row<10;row++){
   int ci=scroll+row;if(ci>=ef.count)break;const auto& c=crtpixel_ae_ui::kEffectControls[ef.start+ci];float y=oy+360+row*35;
   fillRect(s,supplier,surface,ox+5,y,350,33,(row%2)? .075f:.09f,.085f,.10f,1.f);
   const bool sectionStart=(ci==0)||std::strcmp(crtpixel_ae_ui::kEffectControls[ef.start+ci-1].section,c.section)!=0;
   if(sectionStart)drawText(s,supplier,surface,font,c.section,ox+9,y+10,.38f,.61f,.62f);
   drawText(s,supplier,surface,font,c.label,ox+9,sectionStart?y+25:y+22,.88f,.90f,.91f);
   auto* p=params[slotParam(c.slot)];
   if(c.type==crtpixel_ae_ui::ControlType::Slider){
    double v=p->u.fs_d.value;float t=(float)clampd((v-c.minv)/std::max(1e-9,c.maxv-c.minv),0,1);
    fillRect(s,supplier,surface,ox+154,y+15,136,4,.18f,.22f,.25f,1.f);fillRect(s,supplier,surface,ox+154,y+15,136*t,4,.17f,.77f,.72f,1.f);fillRect(s,supplier,surface,ox+150+136*t,y+11,8,12,.48f,.94f,.88f,1.f);
    auto val=valueText(p,c);drawText(s,supplier,surface,font,val.c_str(),ox+296,y+25,.9f,.93f,.94f);
   } else if(c.type==crtpixel_ae_ui::ControlType::Select){
    fillRect(s,supplier,surface,ox+150,y+5,196,24,.12f,.16f,.18f,1.f);auto val=valueText(p,c);drawText(s,supplier,surface,font,val.c_str(),ox+157,y+22,.8f,.94f,.91f);drawText(s,supplier,surface,font,"v",ox+332,y+22,.45f,.8f,.78f);
   } else {
    fillRect(s,supplier,surface,ox+260,y+6,76,22,(float)p->u.cd.value.red/255.f,(float)p->u.cd.value.green/255.f,(float)p->u.cd.value.blue/255.f,1.f);
    auto val=valueText(p,c);drawText(s,supplier,surface,font,val.c_str(),ox+263,y+22,.98f,.98f,.98f);
   }
  }
  const int openSelect=(int)context->plugin_state[2];
  if(openSelect>=scroll&&openSelect<scroll+10){
   const auto& c=crtpixel_ae_ui::kEffectControls[ef.start+openSelect];
   if(c.type==crtpixel_ae_ui::ControlType::Select){
    const int rowY=360+(openSelect-scroll)*35;const int popH=c.optCount*19;const int popY=(rowY+35+popH>725)?rowY-popH:rowY+35;
    fillRect(s,supplier,surface,ox+150,oy+popY,196,(float)popH,.045f,.065f,.075f,1.f);
    int active=(int)std::lround(params[slotParam(c.slot)]->u.fs_d.value);
    for(int k=0;k<c.optCount;k++){float yy=oy+popY+k*19;if(k==active)fillRect(s,supplier,surface,ox+152,yy,192,18,.12f,.42f,.40f,1.f);drawText(s,supplier,surface,font,crtpixel_ae_ui::kOptions[c.optStart+k].label,ox+158,yy+14,.88f,.94f,.94f);}
   }
  }
  const int confirmedIndex=(int)context->plugin_state[0];
  const char* galleryHint=(confirmedIndex==selected)?"Double-click confirmed  |  Drag sliders  |  Pick colors":"Click to preview  |  Double-click to confirm";
  drawText(s,supplier,surface,font,galleryHint,ox+7,oy+733,.48f,.70f,.70f);
  ev->evt_out_flags=PF_EO_HANDLED_EVENT;
 }
 if(font&&s.supplier_suiteP)s.supplier_suiteP->ReleaseObject((DRAWBOT_ObjectRef)font);
 if(drawbotAcquired)AEFX_ReleaseDrawbotSuites(in,out);
 else {
  if(s.path_suiteP)AEFX_ReleaseSuite(in,out,kDRAWBOT_PathSuite,kDRAWBOT_PathSuite_VersionCurrent,nullptr);
  if(s.surface_suiteP)AEFX_ReleaseSuite(in,out,kDRAWBOT_SurfaceSuite,kDRAWBOT_SurfaceSuite_VersionCurrent,nullptr);
  if(s.supplier_suiteP)AEFX_ReleaseSuite(in,out,kDRAWBOT_SupplierSuite,kDRAWBOT_SupplierSuite_VersionCurrent,nullptr);
  if(s.drawbot_suiteP)AEFX_ReleaseSuite(in,out,kDRAWBOT_DrawSuite,kDRAWBOT_DrawSuite_VersionCurrent,nullptr);
 }
 return err;
}

static int localX(PF_EventExtra* e){return (int)e->u.do_click.screen_point.h;}
static int localY(PF_EventExtra* e){return (int)e->u.do_click.screen_point.v;}
static void updateFloat(PF_ParamDef* params[],int pi,double value){auto*p=params[pi];p->u.fs_d.value=value;p->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}
static void setSliderFromPoint(PF_ParamDef* params[],int pi,double mn,double mx,double step,int x){double t=clampd((x-154.0)/136.0,0,1);double v=mn+t*(mx-mn);if(step>0)v=mn+std::round((v-mn)/step)*step;updateFloat(params,pi,clampd(v,mn,mx));}
#ifdef AE_OS_WIN
static void chooseColor(PF_ParamDef* p){COLORREF custom[16]{};CHOOSECOLORW cc{};cc.lStructSize=sizeof(cc);cc.hwndOwner=GetForegroundWindow();cc.rgbResult=RGB(p->u.cd.value.red,p->u.cd.value.green,p->u.cd.value.blue);cc.lpCustColors=custom;cc.Flags=CC_FULLOPEN|CC_RGBINIT;if(ChooseColorW(&cc)){p->u.cd.value.red=GetRValue(cc.rgbResult);p->u.cd.value.green=GetGValue(cc.rgbResult);p->u.cd.value.blue=GetBValue(cc.rgbResult);p->u.cd.value.alpha=255;p->uu.change_flags=PF_ChangeFlag_CHANGED_VALUE;}}
#endif
static PF_Err HandleEvent(PF_InData* in,PF_OutData* out,PF_ParamDef* params[],PF_EventExtra* ev){
 if(ev->e_type==PF_Event_NEW_CONTEXT){if(ev->contextH){(*ev->contextH)->plugin_state[0]=-1;(*ev->contextH)->plugin_state[1]=0;(*ev->contextH)->plugin_state[2]=-1;(*ev->contextH)->plugin_state[3]=-1;}return PF_Err_NONE;}
 if(ev->e_type==PF_Event_DRAW)return DrawPanel(in,out,params,ev);
 if(ev->e_type==PF_Event_ADJUST_CURSOR&&ev->contextH&&ev->effect_win.area==PF_EA_CONTROL){
  auto* context=*ev->contextH;int mx=(int)ev->u.adjust_cursor.screen_point.h,my=(int)ev->u.adjust_cursor.screen_point.v;
  int hover=-1;if(my>=30&&my<318&&mx>=1&&mx<358){int col=std::clamp((mx-1)/51,0,6),row=std::clamp((my-30)/36,0,7);int idx=row*7+col;if(idx<crtpixel_ae_ui::kEffectCount)hover=idx;}
  const int current=context->plugin_state[3]<0?-1:(int)(context->plugin_state[3]/8);
  if(current!=hover){context->plugin_state[3]=hover<0?-1:(A_intptr_t)(hover*8+1);invalidateCustomUI(in,ev);ev->evt_out_flags=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;}
  if(hover>=0)ev->u.adjust_cursor.set_cursor=PF_Cursor_HAND;return PF_Err_NONE;
 }
 if(ev->e_type==PF_Event_IDLE&&ev->contextH&&ev->effect_win.area==PF_EA_CONTROL){
  auto* context=*ev->contextH;const A_intptr_t state=context->plugin_state[3];if(state>=0&&(state%8)<6){context->plugin_state[3]=state+1;invalidateCustomUI(in,ev);ev->evt_out_flags=PF_EO_HANDLED_EVENT|PF_EO_UPDATE_NOW;}return PF_Err_NONE;
 }
 if(ev->e_type!=PF_Event_DO_CLICK&&ev->e_type!=PF_Event_DRAG)return PF_Err_NONE;
 if(!ev->contextH||ev->effect_win.area!=PF_EA_CONTROL)return PF_Err_NONE;
 auto* context=*ev->contextH;int x=localX(ev),y=localY(ev);int selected=selectedEffect(params);
 if(ev->e_type==PF_Event_DO_CLICK){
  if(y>=30&&y<318&&x>=1&&x<358){int col=std::clamp((x-1)/51,0,6),row=std::clamp((y-30)/36,0,7);int idx=row*7+col;if(idx<crtpixel_ae_ui::kEffectCount){const bool alreadySelected=selectedEffect(params)==idx;if(!alreadySelected)applyEffectDefaults(params,idx);if(ev->u.do_click.num_clicks>=2)context->plugin_state[0]=idx;else context->plugin_state[0]=-1;context->plugin_state[3]=idx*8+6;context->plugin_state[1]=0;context->plugin_state[2]=-1;ev->evt_out_flags=PF_EO_HANDLED_EVENT|PF_EO_ALWAYS_UPDATE;invalidateCustomUI(in,ev);}return PF_Err_NONE;}
  if(y>=330&&y<356){if(x>320)context->plugin_state[1]=std::min((A_intptr_t)std::max(0,crtpixel_ae_ui::kEffects[selected].count-10),context->plugin_state[1]+8);else if(x>280)context->plugin_state[1]=std::max((A_intptr_t)0,context->plugin_state[1]-8);context->plugin_state[2]=-1;ev->evt_out_flags=PF_EO_HANDLED_EVENT|PF_EO_ALWAYS_UPDATE;return PF_Err_NONE;}
  const auto& activeEffect=crtpixel_ae_ui::kEffects[selected];int activeScroll=(int)context->plugin_state[1];int open=(int)context->plugin_state[2];
  if(open>=activeScroll&&open<activeScroll+10){const auto& oc=crtpixel_ae_ui::kEffectControls[activeEffect.start+open];if(oc.type==crtpixel_ae_ui::ControlType::Select){int rowY=360+(open-activeScroll)*35;int popH=oc.optCount*19;int popY=(rowY+35+popH>725)?rowY-popH:rowY+35;if(x>=150&&x<=346&&y>=popY&&y<popY+popH){int choice=std::clamp((y-popY)/19,0,oc.optCount-1);updateFloat(params,slotParam(oc.slot),choice);context->plugin_state[2]=-1;ev->evt_out_flags=PF_EO_HANDLED_EVENT|PF_EO_ALWAYS_UPDATE;return PF_Err_NONE;}}}
  if(y>=360&&y<710){const auto& ef=crtpixel_ae_ui::kEffects[selected];int row=(y-360)/35;int ci=(int)context->plugin_state[1]+row;if(ci<0||ci>=ef.count)return PF_Err_NONE;const auto& c=crtpixel_ae_ui::kEffectControls[ef.start+ci];int pi=slotParam(c.slot);if(c.type!=crtpixel_ae_ui::ControlType::Select)context->plugin_state[2]=-1;
   if(c.type==crtpixel_ae_ui::ControlType::Slider){setSliderFromPoint(params,pi,c.minv,c.maxv,c.step,x);ev->u.do_click.send_drag=TRUE;ev->u.do_click.continue_refcon[0]=pi;ev->u.do_click.continue_refcon[1]=2;}
   else if(c.type==crtpixel_ae_ui::ControlType::Select){context->plugin_state[2]=(context->plugin_state[2]==ci)?-1:ci;}
   else {
#ifdef AE_OS_WIN
    chooseColor(params[pi]);
#endif
   }
   ev->evt_out_flags=PF_EO_HANDLED_EVENT|PF_EO_ALWAYS_UPDATE;return PF_Err_NONE;
  }
 } else if(ev->e_type==PF_Event_DRAG){int pi=(int)ev->u.do_click.continue_refcon[0];if(pi>=P_CTRL_BASE&&pi<P_COUNT){const auto& ef=crtpixel_ae_ui::kEffects[selected];for(int j=0;j<ef.count;j++){const auto& c=crtpixel_ae_ui::kEffectControls[ef.start+j];if(c.slot==pi-P_CTRL_BASE&&c.type==crtpixel_ae_ui::ControlType::Slider){setSliderFromPoint(params,pi,c.minv,c.maxv,c.step,x);break;}}ev->evt_out_flags=PF_EO_HANDLED_EVENT|PF_EO_ALWAYS_UPDATE;}}
 return PF_Err_NONE;
}

// ---- Native renderer ------------------------------------------------------
// AE worlds are premultiplied. The core accepts straight RGBA at its boundary
// and stores premultiplied planar floats internally, so unpremultiply on input
// and write the core's premultiplied planes back to AE (never straight RGB).
template<class Pixel,class Channel> static PF_Err renderTypedWorld(
 PF_InData*in,PF_ParamDef*params[],PF_EffectWorld*src,PF_LayerDef*out,
 Channel maxv,bool allowHDR,int outputOffsetX=0,int outputOffsetY=0){
 if(!src||!src->data||!out||!out->data)return PF_Err_BAD_CALLBACK_PARAM;
 const int w=src->width,h=src->height,ow=out->width,oh=out->height;
 if(w<=0||h<=0||ow<=0||oh<=0||outputOffsetX<0||outputOffsetY<0||outputOffsetX+ow>w||outputOffsetY+oh>h)return PF_Err_BAD_CALLBACK_PARAM;
 std::vector<float> rgba((size_t)w*h*4);auto*sd=reinterpret_cast<const unsigned char*>(src->data);auto*od=reinterpret_cast<unsigned char*>(out->data);const int srb=src->rowbytes,drb=out->rowbytes;
 bool hasAlpha=false;
 for(int y=0;y<h;y++){auto*row=reinterpret_cast<const Pixel*>(sd+y*srb);for(int x=0;x<w;x++)if(row[x].alpha<maxv)hasAlpha=true;}
 for(int y=0;y<h;y++){auto*row=reinterpret_cast<const Pixel*>(sd+y*srb);for(int x=0;x<w;x++){const auto&q=row[x];size_t i=((size_t)y*w+x)*4;const float a=std::clamp((float)q.alpha/(float)maxv,0.f,1.f);const float ia=a>1e-8f?1.f/a:0.f;rgba[i]=(float)q.red/(float)maxv*ia;rgba[i+1]=(float)q.green/(float)maxv*ia;rgba[i+2]=(float)q.blue/(float)maxv*ia;rgba[i+3]=a;}}
 try{
  crtpixel::Image input=crtpixel::fromInterleaved(rgba.data(),w,h,4,1.f,true);crtpixel::Context ctx;ctx.scale=(double)in->downsample_x.num/std::max<A_u_long>(1,in->downsample_x.den);ctx.unit=std::sqrt((double)w*h)/(std::max(1e-6,ctx.scale)*1000.0);ctx.frameW=w/std::max(1e-6,ctx.scale);ctx.frameH=h/std::max(1e-6,ctx.scale);ctx.originX=0;ctx.originY=0;ctx.opaque=!hasAlpha;
  int selected=selectedEffect(params);const std::string&id=crtpixel_ae_ui::kEffects[selected].id;crtpixel::EffectParameters ep;
  const auto& ef=crtpixel_ae_ui::kEffects[selected];
  for(int j=0;j<ef.count;j++){const auto& c=crtpixel_ae_ui::kEffectControls[ef.start+j];const auto* p=params[slotParam(c.slot)];
   if(c.type==crtpixel_ae_ui::ControlType::Slider)ep.number[c.id]=p->u.fs_d.value;
   else if(c.type==crtpixel_ae_ui::ControlType::Select){int n=std::clamp((int)std::lround(p->u.fs_d.value),0,std::max(0,c.optCount-1));ep.number[c.id]=n;if(c.optCount)ep.text[c.id]=crtpixel_ae_ui::kOptions[c.optStart+n].key;}
   else {char color[16];std::snprintf(color,sizeof(color),"#%02X%02X%02X",p->u.cd.value.red,p->u.cd.value.green,p->u.cd.value.blue);ep.text[c.id]=color;}
  }
  ctx.seed=(uint32_t)ep.get("seed",1);crtpixel::RenderPipelineOptions po;po.hasAlpha=hasAlpha;po.allowHDR=allowHDR;po.mix=clampd(ep.get("mix",100.0)/100.0,0,1);po.rgbGrain=ep.get("rgbGrain",12);po.rgbGrainSize=ep.get("rgbGrainSize",.8);po.rgbGrainColor=ep.get("rgbGrainColor",35);
  const auto alphaMode=ep.getText("alphaMode","auto");if(alphaMode=="preserve")po.alphaMode=crtpixel::AlphaMode::Preserve;else if(alphaMode=="expand")po.alphaMode=crtpixel::AlphaMode::Expand;else if(alphaMode=="screen")po.alphaMode=crtpixel::AlphaMode::Screen;else po.alphaMode=crtpixel::AlphaMode::Auto;
  const auto signalMode=ep.getText("textSignal","auto");if(signalMode=="shape")po.signalMode=crtpixel::SignalMode::Shape;else if(signalMode=="color")po.signalMode=crtpixel::SignalMode::Color;else if(signalMode=="ink")po.signalMode=crtpixel::SignalMode::Ink;else po.signalMode=crtpixel::SignalMode::Auto;
  auto screen=ep.getText("screenColor","#05080a");auto screenRgb=crtpixel::hexToRgb(screen);po.screenColor={screenRgb[0],screenRgb[1],screenRgb[2]};
  auto result=crtpixel::renderWithPipeline(input,ctx,po,[&](const crtpixel::Image&im,const crtpixel::Context&c){return crtpixel::renderEffect(id,im,c,ep);});
  for(int y=0;y<oh;y++){auto*row=reinterpret_cast<Pixel*>(od+y*drb);for(int x=0;x<ow;x++){const size_t i=(size_t)(y+outputOffsetY)*w+(x+outputOffsetX);const float a=std::clamp(result.a[i],0.f,1.f);Pixel q{};q.alpha=(Channel)(a*maxv);
    auto channel=[&](float v)->Channel{if constexpr(std::is_floating_point_v<Channel>){const float safe=std::isfinite(v)?std::max(0.f,v):0.f;return (Channel)(allowHDR?std::min(safe,65504.f):std::min(safe,a));}else{return (Channel)std::clamp(std::lround(std::clamp(v,0.f,a)*(float)maxv),0l,(long)maxv);}};
    q.red=channel(result.r[i]);q.green=channel(result.g[i]);q.blue=channel(result.b[i]);row[x]=q;}}
 }catch(...){return PF_Err_INTERNAL_STRUCT_DAMAGED;}return PF_Err_NONE;
}
static PF_Err Render(PF_InData*in,PF_OutData*out_data,PF_ParamDef*params[],PF_LayerDef*out){
 auto*src=reinterpret_cast<PF_EffectWorld*>(&params[P_INPUT]->u.ld);
 if(!src||!out)return PF_Err_BAD_CALLBACK_PARAM;
 // Do not infer the format from PF_WORLD_IS_DEEP: that flag distinguishes
 // 8/16-bpc integer worlds only and would misread a 32-bpc float world as 8-bpc.
 AEFX_SuiteScoper<PF_WorldSuite2> worldSuite(in,kPFWorldSuite,kPFWorldSuiteVersion2,out_data);
 PF_PixelFormat srcFormat=PF_PixelFormat_INVALID,dstFormat=PF_PixelFormat_INVALID;
 PF_Err err=worldSuite->PF_GetPixelFormat(src,&srcFormat);if(err)return err;
 err=worldSuite->PF_GetPixelFormat(out,&dstFormat);if(err)return err;
 if(srcFormat!=dstFormat)return PF_Err_BAD_CALLBACK_PARAM;
 switch(srcFormat){
  case PF_PixelFormat_ARGB32:return renderTypedWorld<PF_Pixel8,uint8_t>(in,params,src,out,PF_MAX_CHAN8,false);
  case PF_PixelFormat_ARGB64:return renderTypedWorld<PF_Pixel16,uint16_t>(in,params,src,out,PF_MAX_CHAN16,false);
  case PF_PixelFormat_ARGB128:return renderTypedWorld<PF_PixelFloat,float>(in,params,src,out,1.f,true);
  default:return PF_Err_BAD_CALLBACK_PARAM;
 }
}

// Smart Render state is per-render, immutable once handed to the render
// callback, and released by AE. This keeps all parameter snapshots isolated
// across MFR worker threads; no mutable global render cache is used.
struct CRTPixelSmartState { std::array<PF_ParamDef,P_COUNT> params{}; PF_LRect inputRect{}; };
static void DeleteSmartState(void*data){delete static_cast<CRTPixelSmartState*>(data);}
static PF_Err SmartPreRender(PF_InData*in,PF_OutData*out,PF_PreRenderExtra*extra){
 if(!extra||!extra->input||!extra->output||!extra->cb)return PF_Err_BAD_CALLBACK_PARAM;
 auto*state=new(std::nothrow) CRTPixelSmartState();if(!state)return PF_Err_OUT_OF_MEMORY;
 PF_Err err=PF_Err_NONE;int checked=0;
 for(int i=1;i<P_COUNT;i++){
  if(i==P_GALLERY)continue;
  PF_ParamDef value;AEFX_CLR_STRUCT(value);
  err=PF_CHECKOUT_PARAM(in,i,in->current_time,in->time_step,in->time_scale,&value);
  if(err)break;
  state->params[i]=value;PF_Err ci=PF_CHECKIN_PARAM(in,&value);if(ci){err=ci;break;}checked=i;
 }
 if(err){(void)checked;delete state;return err;}
 PF_RenderRequest req=extra->input->output_request;req.rect.left=0;req.rect.top=0;
 const double sx=(double)in->downsample_x.num/std::max<A_u_long>(1,in->downsample_x.den),sy=(double)in->downsample_y.num/std::max<A_u_long>(1,in->downsample_y.den);
 req.rect.right=(A_long)std::ceil(in->width*sx);req.rect.bottom=(A_long)std::ceil(in->height*sy);req.channel_mask=PF_ChannelMask_ARGB;req.preserve_rgb_of_zero_alpha=FALSE;
 PF_CheckoutResult inputResult{};
 err=extra->cb->checkout_layer(in->effect_ref,P_INPUT,0,&req,in->current_time,in->time_step,in->time_scale,&inputResult);
 if(err){delete state;return err;}
 state->inputRect=inputResult.result_rect;
 extra->output->result_rect=inputResult.result_rect;extra->output->max_result_rect=inputResult.max_result_rect;
 extra->output->solid=inputResult.solid;extra->output->flags=0;extra->output->pre_render_data=state;extra->output->delete_pre_render_data_func=DeleteSmartState;
 return PF_Err_NONE;
}
static PF_Err SmartRender(PF_InData*in,PF_OutData*out,PF_SmartRenderExtra*extra){
 if(!extra||!extra->input||!extra->cb||!extra->input->pre_render_data)return PF_Err_BAD_CALLBACK_PARAM;
 auto*state=static_cast<CRTPixelSmartState*>(extra->input->pre_render_data);PF_EffectWorld*src=nullptr,*dst=nullptr;PF_Err err=extra->cb->checkout_layer_pixels(in->effect_ref,0,&src);if(err)return err;
 err=extra->cb->checkout_output(in->effect_ref,&dst);if(err){(void)extra->cb->checkin_layer_pixels(in->effect_ref,0);return err;}
 std::array<PF_ParamDef*,P_COUNT> params{};for(int i=1;i<P_COUNT;i++)params[i]=&state->params[i];
 A_long ox=extra->input->output_request.rect.left-state->inputRect.left,oy=extra->input->output_request.rect.top-state->inputRect.top;
 AEFX_SuiteScoper<PF_WorldSuite2> worldSuite(in,kPFWorldSuite,kPFWorldSuiteVersion2,out);PF_PixelFormat format=PF_PixelFormat_INVALID;err=worldSuite->PF_GetPixelFormat(src,&format);
 if(!err){switch(format){
  case PF_PixelFormat_ARGB32:err=renderTypedWorld<PF_Pixel8,uint8_t>(in,params.data(),src,dst,PF_MAX_CHAN8,false,(int)ox,(int)oy);break;
  case PF_PixelFormat_ARGB64:err=renderTypedWorld<PF_Pixel16,uint16_t>(in,params.data(),src,dst,PF_MAX_CHAN16,false,(int)ox,(int)oy);break;
  case PF_PixelFormat_ARGB128:err=renderTypedWorld<PF_PixelFloat,float>(in,params.data(),src,dst,1.f,true,(int)ox,(int)oy);break;
  default:err=PF_Err_BAD_CALLBACK_PARAM;break;
 }}
 PF_Err checkin=extra->cb->checkin_layer_pixels(in->effect_ref,0);return err?err:checkin;
}
extern "C" DllExport PF_Err EffectMain(PF_Cmd cmd,PF_InData*in,PF_OutData*out,PF_ParamDef*params[],PF_LayerDef*output,void*extra){PF_Err err=PF_Err_NONE;switch(cmd){case PF_Cmd_ABOUT:err=About(out);break;case PF_Cmd_GLOBAL_SETUP:err=GlobalSetup(in,out);break;case PF_Cmd_PARAMS_SETUP:err=ParamsSetup(in,out);break;case PF_Cmd_EVENT:err=HandleEvent(in,out,params,reinterpret_cast<PF_EventExtra*>(extra));break;case PF_Cmd_RENDER:err=Render(in,out,params,output);break;case PF_Cmd_SMART_PRE_RENDER:err=SmartPreRender(in,out,reinterpret_cast<PF_PreRenderExtra*>(extra));break;case PF_Cmd_SMART_RENDER:err=SmartRender(in,out,reinterpret_cast<PF_SmartRenderExtra*>(extra));break;default:break;}return err;}


// Match the known-good Knitwear SDK entry/export layout supplied in the project library.
extern "C" DllExport int PluginDataEntryFunction2(void* inPtr, void* outPtr, int inFlags, int inReserved) {
    (void)inPtr; (void)outPtr; (void)inFlags; (void)inReserved;
    return 0;
}
