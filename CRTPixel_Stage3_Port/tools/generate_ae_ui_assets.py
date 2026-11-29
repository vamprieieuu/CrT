#!/usr/bin/env python3
"""Embed the 50 Photoshop-panel JPEG previews as compact Drawbot RGB buffers."""
import json
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
CAT=json.loads((ROOT/'catalog/effects.catalog.json').read_text(encoding='utf-8'))
OUT=ROOT/'src/ae/generated/fx_thumbnails.hpp'
W,H=46,26
with OUT.open('w',encoding='utf-8',newline='\n') as f:
    f.write('#pragma once\n#include <cstdint>\nnamespace crtpixel_ae_ui {\n')
    f.write(f'static constexpr int kThumbW={W}, kThumbH={H}, kThumbBytes={W}*{H}*3;\n')
    f.write('struct Thumb { const char* id; const char* name; const uint8_t* rgb; };\n')
    for effect in CAT['effects']:
        image=ROOT/'assets/fx'/f"{effect['id']}.jpg"
        if not image.exists():
            raise SystemExit(f'Missing thumbnail: {image}')
        data=Image.open(image).convert('RGB').resize((W,H),Image.Resampling.LANCZOS).tobytes()
        f.write(f'static const uint8_t kImg_{effect["id"]}[kThumbBytes] = {{')
        for i in range(0,len(data),24):
            f.write(','.join(map(str,data[i:i+24])))
            if i+24<len(data): f.write(',')
        f.write('};\n')
    f.write('static const Thumb kThumbs[] = {\n')
    for effect in CAT['effects']:
        name=effect['name'].replace('"',"'")
        f.write(f'{{"{effect["id"]}","{name}",kImg_{effect["id"]}}},\n')
    f.write('};\nstatic constexpr int kThumbCount=sizeof(kThumbs)/sizeof(kThumbs[0]);\n}\n')
print(f'Embedded {len(CAT["effects"])} thumbnails at {W}x{H} RGB.')
