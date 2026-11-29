# CRTPixel — Phase 3 Native C++ Port Status

## Source of truth and exact catalogue
- Source archive: `CRTPixel Lite Plugin V.1.0.zip`.
- Runtime registry: original `src/effects/index.js` and its imported effect modules.
- A generated source-derived catalogue is stored at `catalog/effects.catalog.json`.
- Catalogue validation from the original runtime registry: **50 effects, 423 section instances, 1,564 control instances, 181 unique control IDs**. The catalogue retains names, taglines, section/control schemas, defaults, photo defaults, art defaults, and text/geometric flags. This is metadata preservation, not renderer completion.
- Photoshop adapters (`src/ps`) are host integration rather than pixel math and are not copied into the native renderer.

## C++ modules currently present
### Core
- Planar floating-point image, premultiplied alpha, unclamped intermediate RGB.
- Host-buffer import/export, padding, flattening, luma, bilinear sampling, shifts.
- PRNG/hash/value noise/FBM, three-box blur, reduced-resolution large blur.
- Color adjustment, scaling, bright-pass, multiscale bloom, spill, shoulder, mix and finalization.

### Structures
- Exact EDT and 2D distance field; signed distance field with sub-pixel coverage.
- Image gradient, pattern sampling, line profile/average, row smearing, image signal and source auto-gain.
- Contour-line behavior in the renderer still needs exact source parity review.

### Display
- Scanlines; aperture/slot/shadow phosphor masks; beam softness and phosphor diffusion.
- NTSC composite artifact generation, chroma bleed and shift.
- Directional/warped line structures.
- Analog grain, RGB grain, static snow, row-weighted static, uneven brightness, barrel curvature, rounded screen edge and vignette.
- Noise field implementation is currently direct per-pixel value-noise evaluation rather than the JS cached row-optimized implementation; deterministic and visual parity must be checked.

### Signal and overlays
- Seeded signal band generation and row fields (shift/tear/stretch/duplicate/dropout/echo).
- RGB channel warp, vertical wave, dropout families, horizontal echoes.
- Seeded HUD blocks and prism flares.

### Shared effect helpers and pipeline utilities
- UI-percent to normalized signal options.
- Monochrome and palette phosphor signal conversion; gradient LUT; tone adjustment.
- Output resolution helpers, source coverage, flat-art detection, dark-art lifting, ink/shape conversion, difference matte, source-coverage compositing and output finalization.
- The complete async JS pipeline (preview cache, cancellation/yield, adaptive backdrop passes and all effect dispatch) is not yet ported as a unified native render entry point.

## Effect renderers translated into C++
1. `classic` — implemented renderer and margin calculation.
2. `phosphor` — implemented renderer and margin calculation.
3. `colorbloom` — implemented renderer and margin calculation.
4. `interference` — implemented renderer and margin calculation.
5. `extreme` — implemented renderer and margin calculation.
6. `chroma` — RGB channel registration, radial spread, seeded fragments, chromatic shadows/echo, defocus, bleed, fringe saturation, scanlines and bloom.
7. `neon` — multiscale edge extraction, primary/secondary phosphor emission, breakup, interior/source contribution, line structure, diffusion and tinted bloom.
8. `scatter` — tone-driven contour/point emission, signed-distance contour lines, clustered phosphor dots, fragmented scan rows, vertical/horizontal interference lines and glow.
9. `streak` — CRT Light Streak: phosphor dot lattice, directional highlight smears, seeded echo rows, flare lines, bloom and hot-core shoulder.
10. `contour` — Phosphor Contour Wave: signed-distance shape contours, tonal spacing, localized wave bands, line breaks, inner/outer rings and glow.
11. `matrix` — RGB Pixel Matrix: triad/grille/cross/LED subpixel layouts, cell drive sampling, gap compensation, scanlines and bloom.
12. `rgbbloom` — RGB Phosphor Bloom: hexagonal dot emission, seeded RGB cluster tint, silhouette fringe separation, glints and channel-spread bloom (algorithmic port; exact JS parity not established).
13–20. `reference.cpp` — eight distinct source-registry renderers: `rgbstrand`, `rgbglow`, `cyandots`, `cyancontour`, `amberlines`, `amberribbons`, `signalscan`, and `signalbreak`. These use shared palette-emission, line-structure, phosphor-mask, signal-warp/dropout/echo, scanline, diffusion and bloom primitives. They are first C++ translations of the source behavior, not pixel-parity-certified ports.
21–30. `bloom_family.cpp` — ten source-registry looks: `prismbloom`, `electricglow`, `arcadeglow`, `thermalbloom`, `acidsignal`, `sunsethalo`, `spectraledge`, `halftonebloom`, `beamtrails`, and `ditherglow`. The implementation includes source LUT stop tables, channel-spread bloom, mask structures, spectral edge emission, halftone dots, ordered dither, acid signal drift/smear, trails, and colored halation. These are initial C++ translations; detailed per-effect source parity remains unverified.

31–50. `dither_family.cpp` — twenty dither-family entry points: `triaddither`, `subpixelscatter`, `arcadebayer`, `bloomdither`, `emberdots`, `neonhaze`, `spectralbayer`, `edgespark`, `chromanoise`, `contourdither`, `ripplehalftone`, `topobayer`, `scanlinedither`, `signalsnow`, `interlacedither`, `lcdshades`, `hexcells`, `onebitglow`, `stipplelight`, and `auroradither`. The port now includes Bayer4 and rank-normalised Bayer8 maps (matching the JS rank construction), IGN thresholds, per-channel screens, rounded-square and phosphor-dot coverage, rotated halftone dots, contour/ripple/hex/stipple structures, palette quantisation, dual-scale aurora treatment, and the bloom/scan/noise finish. The generic screen performs 1–4 footprint samples per render pixel and includes low-frequency wobble/light-flow displacement. A source-control mapping correction added distinct native options for Triad Stripe, Subpixel Contrast, Arcade Levels/Gap, Ember Angle, Bloom Palette Steps/Hue, Scanline Dash Size, and Interlace Field Offset; these no longer have to alias generic shared controls. This improves control semantics, but several remaining look-specific controls and the full bloom/pipeline interactions still need exact wiring and fixture-based verification. A further source review corrected two shared-screen discrepancies: generic `screen()` now derives its tone plane from the brightest premultiplied RGB channel (the JS `intensityPlane`, rather than weighted luma), and its output applies each look's source-defined `energy / mean^comp` compensation. Palette screens now apply their source-defined mean compensation; `mlv()` caps the input at 1.0 as the JS implementation does. These changes are source-derived but still require golden-frame confirmation. A further coordinate-space correction keeps the dither cell pitch in document units (`cell * ctx.unit`) while scaling only the blur radius into render pixels (`cell * blur * ctx.unit * ctx.scale`); the previous code incorrectly multiplied the cell pitch by render scale even though screen samples were already converted back to document coordinates. This prevented preview-scale renders from preserving the same document-space grid.

**Renderer entry-point coverage: 50/50.** All fifty source effect IDs now have a C++ renderer entry point across the individual and family modules. This is not the same as complete faithful porting: the reference, bloom and dither family renderers still require detailed source-vs-C++ parity review, and some shared behavior is still approximated. Do not treat 50/50 entry points as 50 visually verified effects.

## Validation
- Local CMake build: passed with the available compiler.
- CTest: 2/2 tests passed (core test executable and source-derived effect catalogue validation), with coverage for the core, structures, display, signal, overlays, common helpers, pipeline utilities, and fifty effect renderer entry points, including opaque and transparent-alpha smoke cases for the newly added renderers.
- These tests establish compilation, basic execution, dimensions and finite-value behavior. The Debug test suite also passes under AddressSanitizer + UndefinedBehaviorSanitizer after fixing the RGB Bloom cluster-index overflow. They do **not** establish pixel-identical equivalence with the original JavaScript.
- No JS-vs-C++ golden-frame suite has been completed. No Windows/MSVC or After Effects SDK build has been run. This project is not an AEX.

## Remaining work before Phase 3 can be closed
1. Complete source-faithful review and correction of all fifty renderer entry points. Highest-risk current gaps are completing all dither per-look control wiring, validating supersampling/flow-field parity against JS fixtures, exact LUT/palette behavior, and reference/bloom family details.
2. Finish exact contour/shape line behavior and review display/signal coordinate, alpha and deterministic-seed parity.
3. Port the full JS pipeline orchestration, including adaptive transparency/backdrop rendering, cache semantics, cancellation checkpoints, text/ink/shape routes, mix and final alpha.
4. Build automated JS-vs-C++ golden fixtures for every renderer at defaults and representative extremes, with opaque/transparent/text sources, several dimensions/scales and seeds; quantify per-channel errors and resolve them.
5. Only after all 50 renderers and shared behavior pass parity checks, move to AE SDK integration and AEX packaging.

## Extended Phase 3 work — 29 November 2026

### Five remaining workstreams: current disposition
1. **50-renderer source audit and fidelity pass:** the complete original `src/effects/` and `src/engine/` tree was recovered from the supplied ZIP's primary project path and inspected. A per-effect source-to-C++ map is in `docs/PHASE3_EFFECT_SOURCE_AUDIT.md`. All 50 IDs are mapped to native entry points. This closes the inventory/coverage audit, not the pixel-parity work: several reference/bloom-family renderers and finishing stages remain approximations.
2. **Contour/shape/display parity:** the Contour renderer now uses the source's blended `signalOf` drive (`0.6*luma + 0.4*maxChannel`), the source tone coefficients (`contrast*0.8`, `brightness*0.6`), and neutral white phosphor/glow emission for ink mode. A full native source/alpha pipeline callback was added, including auto alpha/signal routing, dark-art lifting, flat-art shape routing, text-emitter hook, adaptive 2%-backdrop rendering and matting, image-coverage preservation, explicit alpha preservation, mix, and final alpha. This is the orchestration layer; it still needs host integration and JS-vs-C++ numeric verification.
3. **Pipeline orchestration:** `renderWithPipeline()` now provides a reusable native callback boundary for effect dispatch. It deliberately does not pretend to implement the JS preview LRU cache, cooperative cancellation/yield scheduling, or all host-specific text bounds/emitters automatically; those remain integration work.
4. **JS reference fixtures:** 100 deterministic original-JS reference frames have been generated for all 50 effects (opaque and transparent-alpha input, 24x18, fixed seed). Each binary fixture has dimensions, a format signature, SHA-256 in `tests/golden_js/manifest.json`, and is validated by CTest. Regeneration is available with `tools/generate_js_golden.js <original-src-root> <output-dir>`. A second independent generation produced an identical manifest. These are valid source baselines, but an automated per-effect C++ comparator is not yet connected because effect-specific parameter translation and the full native dispatcher are not complete.
5. **Safety/build validation:** tests now keep C++ assertions enabled even in Release (`-UNDEBUG` / `/UNDEBUG`), so Release CTest is not silently running with assertions removed. The test suite fuzzes all 20 Dither looks across tiny/odd dimensions, multiple render scales, alpha modes, seeds, and out-of-range parameter values; it also exercises all 50 public renderer entry points on 1x1 and 3x5 inputs at 0.25x and 1.5x. Release CTest is 3/3; ASan+UBSan CTest is 3/3; a clean Release build reports zero compiler warnings.

### Dither family fidelity corrections in this pass
- Replaced the former single-pass Aurora approximation with two independent fine/coarse screen renders, separate cell pitches and blur radii, separate `energy / mean^comp` compensation, source flow displacement, wave modulation, and the original green/cyan + violet mixing equations.
- Restored the dedicated per-look control dimensions for Ember dot size, Neon Haze/solid range, Spectral matrix offset/tint, Edge Spark width/edge/interior, Chroma channel drift, Contour smoothness/levels, Ripple bend/dot size, Topo bands/contour strength, Scanline dash/jitter, Snow bands/roll, Interlace field offset, Hex fill, One-Bit bias, and Stipple scatter/dot size.
- Corrected the source formulas for Contour Dither, Ripple Halftone, Topo Bayer, Scanline Dither, Signal Snow, Interlace Dither, and Edge Spark, including their required blurred auxiliary planes and edge-gradient field.
- Corrected Dither generic-screen compensation default (`comp=1` when the JS source omits it), Contour's 3x supersample setting, Subpixel's slot-mask compensation, Arcade's shadow-mask size, Chroma Noise energy, and LCD/Bloom weighted-luma palette input. LCD's source `floor:1` now emits full palette intensity per active shade.

### Phase 3 closure decision
**Phase 3 remains open.** The five workstreams above have materially advanced, but the JS golden frames are not yet compared against C++ output for all 50 effects; some per-look pre/post stages and custom Bloom/halation behavior remain approximate; the native pipeline still needs cache/cancellation and host parameter dispatch; and no Windows/MSVC + After Effects SDK build has been run. Do not label this a complete faithful port or an AEX build yet.

## Native dispatch, source defaults, and host adapter — 29 November 2026

- Added `include/crtpixel/dispatcher.hpp` and `src/dispatcher.cpp`: a stable dispatch boundary for all 50 original effect IDs. It maps original control IDs into each native options struct and routes the ID to the appropriate individual/reference/Bloom/Dither renderer.
- Added a 50-ID dispatcher regression pass at default values and a second pass with representative common overrides. Unknown IDs are explicitly rejected.
- Added `tools/generate_cpp_defaults.js` and generated `tests/generated_source_defaults.hpp` from the original JS registry. The header captures default and photo/art default maps for all 50 effects, both opaque and alpha.
- Added `tools/compare_js_golden.cpp`; CTest now compares all 100 original JS fixtures against the native dispatcher + pipeline and writes `build/js_cpp_parity.csv`. The complete 100-row comparison is archived at `docs/js_cpp_parity_2026-11-29.csv`; the interpretation and worst discrepancies are in `docs/PHASE3_PARITY_REPORT.md`.
- Corrected a shared tone-normalization bug: C++ `applyTone()` previously applied UI percentages as whole fractions. Contrast, brightness, black level and saturation are now normalized exactly as the JS `tone()` helper expects.
- Reworked RGB Bloom to use the source's 33-entry mean-coverage and lit-response tables, average three primary-cluster hues for the preview-scale smooth path, source cluster tinting, source glint blur axes, and correct tone coefficients. RGB Bloom now compares at MAE 0.0011 (opaque) and 0.0044 (alpha) on the default fixtures.
- Reworked Matrix smooth-preview output using source-style 33-entry mean/lit tables and tone normalization. Matrix now compares at MAE 0.0003 (opaque) and 0.0313 (alpha) on the default fixtures.
- Added shared RGB grain to native pipeline processing, including the paired adaptive backdrop renders.
- At the initial adapter checkpoint, added a Windows x64 After Effects adapter source, PiPL definition, MSVC/CMake build target, PowerShell build script, and Windows GitHub Actions workflow. That initial adapter used a generic 50-effect popup and shared controls; the later Drawbot custom gallery/control implementation is recorded in the 29 Nov custom-UI section below.

### Validation after this pass
- Clean Release build: success; compiler warnings: **0**.
- Release CTest: **4/4 passed** (core + dispatcher fuzz/smoke, source catalogue, JS fixture hashes, and 100-case JS/C++ comparator execution).
- ASan + UBSan CTest: **4/4 passed**.
- The 100-case default-fixture comparator currently has mean MAE **0.103069**, median MAE **0.086367**, and maximum MAE **0.672745**. This is measurable progress, not acceptable proof of pixel parity. The worst remaining family differences are recorded in `docs/PHASE3_PARITY_REPORT.md`.
- Windows/MSVC and actual After Effects execution have **not** been run in this Linux environment. The AEX target and CI build path are prepared but an AEX binary is not included or claimed as built.

**Phase 3 remains open.** The largest remaining native-side task is source-faithful correction of Bloom/Dither family algorithms and transparent-alpha behavior. The final AE-specific parameter UI, Smart Render/MFR validation, 32-bpc support, and host-side testing remain outstanding. User-side AE testing should begin only after a successful Windows build produces `CRTPixel.aex`.

## Bloom-family fidelity pass — 29 November 2026 (continued)

- Replaced the approximate Bloom-family front end with the source's common `build()` sequence: detail glow; adaptive exposure and tone; highlight protection; source palette mapping; look-specific signal; composite artifact/bleed; beam softness; RGB convergence; chromatic distortion; phosphor structure; scanlines; shadow-weighted analog grain; diffusion; signal-image bloom/halation; black tint; vignette; spill; and highlight shoulder.
- Corrected which looks use a photo palette versus a text-only LUT: Arcade Glow, Spectral Edge, and Halftone Bloom no longer incorrectly recolor photographs with their text palette.
- Kept the pre-display signal image separate from the post-display image for Bloom/Halation, matching the JS source's `A.im` versus `B.im` cache stages.
- The 100-case fixture mean MAE is now **0.103913**, median **0.076761**, maximum **0.509718**. Several opaque Bloom-family cases improved to approximately 0.01 MAE; the alpha/adaptive Bloom family and Dither family remain the principal parity gaps. See the refreshed `docs/PHASE3_PARITY_REPORT.md` and CSV.


## Native AE custom controls and preset gallery — 29 November 2026

- Replaced the previous generic 50-item popup/shared-control surface with an AE Drawbot custom Effect Controls panel.
- Embedded all 50 original `icons/fx/*.jpg` preview images into the plugin as 46x26 RGB buffers; the panel displays them together in a 7-column grid, matching the original Photoshop gallery structure.
- Generated the per-effect UI catalog from `catalog/effects.catalog.json`: all 50 effects, 423 section instances, 1,564 control instances, 182 typed parameter slots, and 432 select-option entries.
- The selected effect renders its original section and control order. Sliders are click/drag controls, selects open an option list, and color controls invoke the Windows color picker. Per-effect defaults, ranges, steps, units, option labels/keys and color defaults are preserved.
- The custom UI values are copied into `EffectParameters` and the native pipeline, including source mix, seed, alpha mode, text signal and screen color. Hidden backing parameters remain native AE keyframeable parameters outside the Effect Controls list.
- Added `tests/ae_ui_catalog_tests.cpp`, `tools/validate_ae_ui.js`, and generator scripts. Release CTest is now 6/6 and ASan/UBSan CTest is 6/6, including checks for all 50 thumbnails, 1,564 control records, 182 slots and 432 select options.
- The AE custom UI source uses Adobe Drawbot suites and `comdlg32`; the supplied AE 2023 SDK is staged under `extern/AfterEffectsSDK/Examples` and the Windows build script now builds the UI catalog test too.

**Boundary:** this environment is Linux. The portable catalog/image tests pass, but the Windows/MSVC AEX target and the custom panel have not been compiled or run inside After Effects here. 32-bpc, Smart Render/MFR and live host interaction remain outside this validated build. The Windows build plus AE 2023 load/render check is still required.

## Renderer parity, 32-bpc Float, Smart Render and MFR — 29 November 2026 (latest)

### Source-faithful renderer corrections
- Ported the shared Color Bloom `build()` signal/display sequence into all twenty Dither renderers, including the detail-glow/tone/palette stages, composite/beam/RGB processing, scanline/grain/diffusion stages, and separated pre-display bloom source.
- Removed nonzero fallback defaults for optional Bloom/Dither controls that are absent from a given source effect. This prevents unrelated looks from receiving hidden chromatic/composite processing.
- Corrected LCD Shades' common palette to the source flat LUT while retaining the LCD palette for the pixel-screen structure.
- Replaced the Spectral Edge/Electric Glow approximate gradient helper with the source edge-field document-space gradient, magnitude cap, hue direction, and opaque/transparent interior retention behavior.
- Replaced the Beam Trails row-smear approximation with source-style per-channel exponential trail accumulation.
- Converted derived procedural seed arithmetic to unsigned 32-bit operations; high-seed UBSan coverage is now included.

### Latest golden comparison
- All **100/100** original-JS default fixtures are compared in CTest.
- Mean MAE: **0.038809** (previous baseline 0.103913).
- Median MAE: **0.031667** (previous baseline 0.076761).
- Maximum MAE: **0.121279** (`ditherglow`, alpha; previous baseline 0.509718).
- Beam Trails alpha: 0.04414; Sunset Halo alpha: 0.04663; Thermal Bloom alpha: 0.03119; Spectral Edge alpha: 0.03545; Electric Glow alpha: 0.03343; LCD Shades alpha: 0.04818.
- Current highest remaining cases include Dither Glow alpha, Aurora Dither alpha, Amber Ribbons alpha, and RGB Glow alpha. These remain real fidelity gaps; no claim of pixel identity is made.
- Full table: `docs/PHASE3_PARITY_REPORT.md`; raw rows: `docs/js_cpp_parity_2026-11-29.csv`.

### AE render contract now implemented in source
- `PF_OutFlag2_SUPPORTS_SMART_RENDER`, `PF_OutFlag2_FLOAT_COLOR_AWARE`, and `PF_OutFlag2_SUPPORTS_THREADED_RENDERING` are advertised.
- Added `PF_Cmd_SMART_PRE_RENDER` and `PF_Cmd_SMART_RENDER` handlers, per-render immutable parameter snapshots, pre-render cleanup callback, full-frame input checkout, tile crop, and pixel-format dispatch for `PF_Pixel8`, `PF_Pixel16`, and `PF_PixelFloat` (`ARGB32`, `ARGB64`, `ARGB128`).
- AE input worlds are unpremultiplied before the core import; output uses the core's premultiplied planes. Float output preserves over-range RGB on the non-adaptive/opaque route.
- Added static render-contract validation and a concurrent deterministic core-render test using a high 32-bit seed.

### Latest validation and remaining release gate
- Release CTest: **8/8 passed**.
- ASan + UBSan CTest: **8/8 passed** with `UBSAN_OPTIONS=halt_on_error=1`.
- The portable Release build completed with no compiler diagnostics in the latest incremental build.
- The AE Smart Render/float/MFR adapter has not yet been compiled with Windows MSVC or run inside After Effects. SDK-header inspection and static contract tests are not a substitute for that host validation.
- Phase 3 is **not yet release-closed**: the remaining renderer parity cases need additional source comparison, and Windows/MSVC AEX build + PiPL + AE 2023 SmartFX/32-bpc/MFR tests are still required.
