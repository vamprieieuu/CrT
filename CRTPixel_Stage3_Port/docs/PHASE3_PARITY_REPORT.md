# CRTPixel — JS/C++ Golden Comparison Report

Generated from **100 deterministic original-JS fixtures** in `tests/golden_js/`. Each of 50 effects is compared in Opaque and Alpha modes at 24×18, seed 713, source registry defaults. The comparison includes RGBA values (1,728 values per case).

## Current aggregate result

- Cases compared: **100/100**
- Mean per-case MAE: **0.038809064**
- Median per-case MAE: **0.031667245**
- Highest per-case MAE: **0.121278646** (ditherglow, alpha)
- Improvement over the previous 29-Nov baseline: mean **62.7%**, median **58.7%**, maximum **76.2%**.

**Interpretation:** parity has improved substantially, but the renderer is not pixel-identical. These are default-setting small-frame fixtures, not proof for text, logos, high-resolution imagery, control extremes, or animation.

## Largest average discrepancies by effect

| Effect | Mean MAE (Opaque + Alpha) |
|---|---:|
| `rgbglow` | 0.103486 |
| `ditherglow` | 0.103074 |
| `halftonebloom` | 0.097331 |
| `auroradither` | 0.094416 |
| `amberribbons` | 0.091257 |
| `rgbstrand` | 0.088289 |
| `cyandots` | 0.082707 |
| `cyancontour` | 0.078498 |
| `contourdither` | 0.070334 |
| `scatter` | 0.068725 |
| `arcadeglow` | 0.061759 |
| `lcdshades` | 0.047026 |
| `amberlines` | 0.046770 |
| `ripplehalftone` | 0.045629 |
| `emberdots` | 0.045348 |
| `spectralbayer` | 0.044133 |
| `streak` | 0.043255 |
| `signalbreak` | 0.038491 |
| `signalscan` | 0.036289 |
| `signalsnow` | 0.034824 |

## Highest per-case discrepancies

| Effect | Mode | MAE | RMSE | Max absolute error |
|---|---|---:|---:|---:|
| `ditherglow` | alpha | 0.121279 | 0.265468 | 0.999157 |
| `auroradither` | alpha | 0.116271 | 0.192142 | 0.882098 |
| `amberribbons` | alpha | 0.114838 | 0.199210 | 0.790018 |
| `rgbglow` | alpha | 0.108739 | 0.159742 | 0.603051 |
| `rgbstrand` | alpha | 0.103253 | 0.168592 | 0.876392 |
| `contourdither` | alpha | 0.101400 | 0.205622 | 0.903337 |
| `halftonebloom` | alpha | 0.099217 | 0.141323 | 0.427034 |
| `rgbglow` | opaque | 0.098233 | 0.171360 | 0.665540 |
| `halftonebloom` | opaque | 0.095446 | 0.148742 | 0.429015 |
| `cyandots` | alpha | 0.093765 | 0.142239 | 0.605988 |
| `cyancontour` | alpha | 0.092885 | 0.170752 | 0.844913 |
| `scatter` | opaque | 0.089565 | 0.184377 | 0.887744 |
| `ditherglow` | opaque | 0.084870 | 0.225659 | 0.988246 |
| `arcadeglow` | alpha | 0.074357 | 0.144165 | 0.712073 |
| `rgbstrand` | opaque | 0.073325 | 0.153646 | 0.631642 |
| `auroradither` | opaque | 0.072560 | 0.169741 | 0.871050 |
| `cyandots` | opaque | 0.071650 | 0.142419 | 0.734896 |
| `amberribbons` | opaque | 0.067676 | 0.131689 | 0.570308 |
| `cyancontour` | opaque | 0.064111 | 0.130548 | 0.633210 |
| `spectralbayer` | alpha | 0.062071 | 0.096931 | 0.405312 |
| `streak` | alpha | 0.059555 | 0.084905 | 0.313909 |
| `emberdots` | alpha | 0.056959 | 0.098163 | 0.508082 |
| `amberlines` | alpha | 0.054407 | 0.095856 | 0.818554 |
| `ripplehalftone` | alpha | 0.051999 | 0.078000 | 0.313380 |
| `contour` | alpha | 0.050755 | 0.064044 | 0.176865 |
| `arcadeglow` | opaque | 0.049160 | 0.112882 | 0.576104 |
| `lcdshades` | alpha | 0.048181 | 0.090787 | 0.478965 |
| `scatter` | alpha | 0.047884 | 0.091670 | 0.548982 |
| `sunsethalo` | alpha | 0.046627 | 0.068374 | 0.270297 |
| `lcdshades` | opaque | 0.045871 | 0.099695 | 0.496490 |

## Fidelity corrections in this pass

- Added the shared Color Bloom `build()` signal/display stages to all twenty Dither looks: detail glow, tone/gain, highlight protection, palette mapping, composite bleed, beam softness, RGB/chromatic alignment, scanlines, grain, diffusion, bloom/halation, black tint, vignette, spill, and shoulder.
- Corrected optional-control defaults: controls absent from a source look now stay disabled instead of inheriting unrelated nonzero family defaults. This removed accidental composite/chromatic processing from palette-only looks.
- Corrected LCD Shades to use the source `LUT.flat` in the common palette stage while retaining `LUT.lcd` for its four-shade pixel screen.
- Rebuilt Spectral Edge/Electric Glow edge-field sampling with the source document-space gradient scale, magnitude cap, and opaque/transparent interior retention rules.
- Replaced the Beam Trails approximation with source-style per-channel exponential scan-direction trail accumulation.
- Converted derived noise seeds to unsigned 32-bit operations to eliminate signed-overflow undefined behavior under high seed values.
- Corrected AE boundary alpha handling: unpremultiply incoming AE worlds before core import and write the core premultiplied planes back to AE worlds.
- Added a float-aware `ARGB128` Smart Render route, per-render immutable parameter snapshots, full-frame input checkout/cropped output writes, and threaded-render capability declaration. These host paths are source-validated but still require Windows/MSVC and AE host execution.

## Current targeted results

| Effect | Opaque MAE | Alpha MAE |
|---|---:|---:|
| `beamtrails` | 0.005867 | 0.044140 |
| `sunsethalo` | 0.009800 | 0.046627 |
| `thermalbloom` | 0.009489 | 0.031193 |
| `spectraledge` | 0.010763 | 0.035449 |
| `electricglow` | 0.010391 | 0.033427 |
| `spectralbayer` | 0.026196 | 0.062071 |
| `chromanoise` | 0.001093 | 0.017740 |
| `contourdither` | 0.039267 | 0.101400 |
| `lcdshades` | 0.045871 | 0.048181 |
| `ditherglow` | 0.084870 | 0.121279 |
| `auroradither` | 0.072560 | 0.116271 |

## Remaining parity work

- The largest current case is `ditherglow` alpha (MAE 0.121279), followed by `auroradither` alpha (0.116271), `amberribbons` alpha (0.114838), `rgbglow` alpha (0.108739).
- Several source-specific dither structures and some reference-family renderers still need exact formula/control review. The current fixture set does not include text/shape signal routing or non-default parameter sweeps.
- A low average MAE is not a release substitute for visual review in After Effects at full resolution and for real footage.

## Validation

- Release CTest: **8/8 passed**.
- ASan + UBSan CTest: **8/8 passed**, including a high 32-bit seed stress case.
- The portable Release build completed without compiler warnings in the latest build.
- Windows/MSVC AEX compilation, PiPL processing, AE 2023 loading, Smart Render tile behavior, 32-bpc Float rendering, and multi-frame rendering remain unexecuted in this Linux environment.

CSV source: `docs/js_cpp_parity_2026-11-29.csv`.
