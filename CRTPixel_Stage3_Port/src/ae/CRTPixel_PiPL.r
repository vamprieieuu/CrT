#include "AEConfig.h"
#include "AE_EffectVers.h"
#ifndef AE_OS_WIN
#include "AE_General.r"
#endif
resource 'PiPL' (16000) {
 { Kind { AEEffect }, Name { "CRTPixel Native" }, Category { "CRTPixel" },
#ifdef AE_OS_WIN
#ifdef AE_PROC_INTELx64
 CodeWin64X86 { "EffectMain" },
#endif
#endif
 AE_PiPL_Version { 2, 0 },
 AE_Effect_Spec_Version { PF_PLUG_IN_VERSION, PF_PLUG_IN_SUBVERS },
 AE_Effect_Version { 65536 }, AE_Effect_Info_Flags { 0 },
 AE_Effect_Global_OutFlags { 0x02008000 }, AE_Effect_Global_OutFlags_2 { 0x08001400 },
 AE_Effect_Match_Name { "CRTPixel Native" }, AE_Reserved_Info { 0 },
 AE_Effect_Support_URL { "https://www.adobe.com" }
 }
};
