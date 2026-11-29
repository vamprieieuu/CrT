const fs = require('fs');
const p = require('path');
const root = p.resolve(__dirname, '..');
const ae = fs.readFileSync(p.join(root, 'src/ae/CRTPixelAE.cpp'), 'utf8');
const pipeline = fs.readFileSync(p.join(root, 'include/crtpixel/pipeline.hpp'), 'utf8');
const core = fs.readFileSync(p.join(root, 'src/pipeline.cpp'), 'utf8');
const checks = [
  ['Smart Render advertised', /PF_OutFlag2_SUPPORTS_SMART_RENDER/.test(ae)],
  ['Float color advertised', /PF_OutFlag2_FLOAT_COLOR_AWARE/.test(ae)],
  ['ARGB32 explicitly registered', /PF_AddSupportedPixelFormat\(in->effect_ref,PF_PixelFormat_ARGB32\)/.test(ae)],
  ['ARGB64 explicitly registered', /PF_AddSupportedPixelFormat\(in->effect_ref,PF_PixelFormat_ARGB64\)/.test(ae)],
  ['ARGB128 explicitly registered', /PF_AddSupportedPixelFormat\(in->effect_ref,PF_PixelFormat_ARGB128\)/.test(ae)],
  ['Threaded rendering advertised', /PF_OutFlag2_SUPPORTS_THREADED_RENDERING/.test(ae)],
  ['Smart pre-render handler', /PF_Cmd_SMART_PRE_RENDER:err=SmartPreRender/.test(ae)],
  ['Smart render handler', /PF_Cmd_SMART_RENDER:err=SmartRender/.test(ae)],
  ['Float ARGB128 path', /PF_PixelFormat_ARGB128/.test(ae) && /PF_PixelFloat,float/.test(ae)],
  ['Legacy renderer queries actual pixel formats', /static PF_Err Render\([\s\S]*?PF_GetPixelFormat\(src,&srcFormat\)/.test(ae)],
  ['Legacy renderer dispatches float ARGB128', /case PF_PixelFormat_ARGB128:return renderTypedWorld<PF_PixelFloat,float>/.test(ae)],
  ['Per-render parameter snapshot', /struct CRTPixelSmartState/.test(ae) && /new\(std::nothrow\) CRTPixelSmartState/.test(ae)],
  ['Source default seed fallback', /ctx\.seed=\(uint32_t\)ep\.get\(\"seed\",1\)/.test(ae)],
  ['Pre-render state cleanup callback', /delete_pre_render_data_func=DeleteSmartState/.test(ae)],
  ['Smart input checkout/checkin', /checkout_layer_pixels/.test(ae) && /checkin_layer_pixels/.test(ae)],
  ['Premultiplied input unpremultiplication', /const float ia=a>1e-8f\?1\.f\/a:0\.f/.test(ae)],
  ['Premultiplied output writeback', /q\.red=channel\(result\.r\[i\]\)/.test(ae)],
  ['HDR option is explicit', /bool allowHDR=false/.test(pipeline) && /po\.allowHDR=allowHDR/.test(ae)],
  ['HDR RGB is not clipped to alpha', /if\(!allowHDR\)\{r=std::min\(r,a\)/.test(core)],
  ['No process-global mutable frame cache', !/static\s+(std::vector|std::map|Image)\s*</.test(ae)]
];
let bad=0;
for(const [name,ok] of checks){console.log(`${ok?'PASS':'FAIL'} ${name}`);if(!ok)bad++;}
if(bad)process.exit(1);
console.log(`AE render contract: ${checks.length}/${checks.length} checks passed`);
