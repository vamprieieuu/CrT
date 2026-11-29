# Phase 3 — Source-to-C++ effect audit

Source registry count: **50**. Groups: 12 individual, 8 reference, 10 bloom-family, 20 dither-family.

**Important:** this is an implementation-coverage map, not a claim of pixel parity. Every mapped C++ renderer has an entry point and smoke/fuzz execution. Exact parameter-by-parameter and image-by-image equivalence remains open for family renderers.

| # | Effect ID | C++ implementation | Port status |
|---:|---|---|---|
| 1 | `classic` | `src/effects/classic.cpp` | Individual C++ translation; source review ongoing |
| 2 | `phosphor` | `src/effects/phosphor.cpp` | Individual C++ translation; source review ongoing |
| 3 | `colorbloom` | `src/effects/colorbloom.cpp` | Individual C++ translation; source review ongoing |
| 4 | `interference` | `src/effects/interference.cpp` | Individual C++ translation; source review ongoing |
| 5 | `extreme` | `src/effects/extreme.cpp` | Individual C++ translation; source review ongoing |
| 6 | `rgbstrand` | `src/effects/reference.cpp` | Family translation; per-look fidelity review ongoing |
| 7 | `rgbglow` | `src/effects/reference.cpp` | Family translation; per-look fidelity review ongoing |
| 8 | `cyandots` | `src/effects/reference.cpp` | Family translation; per-look fidelity review ongoing |
| 9 | `cyancontour` | `src/effects/reference.cpp` | Family translation; per-look fidelity review ongoing |
| 10 | `amberlines` | `src/effects/reference.cpp` | Family translation; per-look fidelity review ongoing |
| 11 | `amberribbons` | `src/effects/reference.cpp` | Family translation; per-look fidelity review ongoing |
| 12 | `signalscan` | `src/effects/reference.cpp` | Family translation; per-look fidelity review ongoing |
| 13 | `signalbreak` | `src/effects/reference.cpp` | Family translation; per-look fidelity review ongoing |
| 14 | `prismbloom` | `src/effects/bloom_family.cpp` | Family translation; per-look fidelity review ongoing |
| 15 | `electricglow` | `src/effects/bloom_family.cpp` | Family translation; per-look fidelity review ongoing |
| 16 | `arcadeglow` | `src/effects/bloom_family.cpp` | Family translation; per-look fidelity review ongoing |
| 17 | `thermalbloom` | `src/effects/bloom_family.cpp` | Family translation; per-look fidelity review ongoing |
| 18 | `acidsignal` | `src/effects/bloom_family.cpp` | Family translation; per-look fidelity review ongoing |
| 19 | `sunsethalo` | `src/effects/bloom_family.cpp` | Family translation; per-look fidelity review ongoing |
| 20 | `spectraledge` | `src/effects/bloom_family.cpp` | Family translation; per-look fidelity review ongoing |
| 21 | `halftonebloom` | `src/effects/bloom_family.cpp` | Family translation; per-look fidelity review ongoing |
| 22 | `beamtrails` | `src/effects/bloom_family.cpp` | Family translation; per-look fidelity review ongoing |
| 23 | `ditherglow` | `src/effects/bloom_family.cpp` | Family translation; per-look fidelity review ongoing |
| 24 | `chroma` | `src/effects/chroma.cpp` | Individual C++ translation; source review ongoing |
| 25 | `contour` | `src/effects/contour.cpp` | Individual C++ translation; source review ongoing |
| 26 | `matrix` | `src/effects/matrix.cpp` | Individual C++ translation; source review ongoing |
| 27 | `neon` | `src/effects/neon.cpp` | Individual C++ translation; source review ongoing |
| 28 | `streak` | `src/effects/streak.cpp` | Individual C++ translation; source review ongoing |
| 29 | `scatter` | `src/effects/scatter.cpp` | Individual C++ translation; source review ongoing |
| 30 | `rgbbloom` | `src/effects/rgbbloom.cpp` | Individual C++ translation; source review ongoing |
| 31 | `triaddither` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 32 | `subpixelscatter` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 33 | `arcadebayer` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 34 | `bloomdither` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 35 | `emberdots` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 36 | `neonhaze` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 37 | `spectralbayer` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 38 | `edgespark` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 39 | `chromanoise` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 40 | `contourdither` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 41 | `ripplehalftone` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 42 | `topobayer` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 43 | `scanlinedither` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 44 | `signalsnow` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 45 | `interlacedither` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 46 | `lcdshades` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 47 | `hexcells` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 48 | `onebitglow` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 49 | `stipplelight` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |
| 50 | `auroradither` | `src/effects/dither_family.cpp` | Family translation; per-look fidelity review ongoing |

## Source files audited
- `src/effects/index.js` — authoritative registry and tuned defaults
- All 17 source effect modules under `src/effects/`
- All 8 shared engine modules under `src/engine/`
- Shared effect helpers in `src/effects/common.js`
- Full `dither.js` and `bloom.js` internals, including all 20 Dither looks and 10 Bloom looks

## Current fidelity fixes in this pass
- Aurora Dither now runs two independent screen passes at their own cell pitch, blur radius, brightness compensation, and wave displacement; the green/cyan fine layer and violet coarse layer are combined using the source mixing equations.
- Dither-specific controls are no longer collapsed into shared generic values for Ember, Neon Haze, Spectral Bayer, Edge Spark, Chroma Noise, Contour Dither, Ripple Halftone, Topo Bayer, Scanline Dither, Signal Snow, Interlace, Hex Cells, One-Bit Glow, and Stipple Light.
- Palette-screen tone now uses weighted luma for Bloom Dither and LCD Shades; LCD floor=1 emits the palette level at full intensity rather than multiplying by the quantized tone.
- Contour renderer uses the source `signalOf` blend and source tone coefficients; ink emission colors are neutral white as in `emitColor`.
- Generic render pipeline now owns alpha/signal routing, dark-art lift, flat-art shape routing, paired dark-backdrop matting, image coverage preservation, explicit alpha preservation, mix, text emitter callback, and final alpha.

## Not yet closed
- The 50 C++ renderers still need numeric JS-vs-C++ comparisons and remaining per-look finishing stages (notably custom Bloom/halation, source preprocessing, and several family controls).
- Contour/shape/structure engines need full fixture comparisons for photos, transparency, text, and preview scales.
- The 100 original-JS golden fixtures are captured and validated, but an automated comparator against all 50 C++ renderer outputs is not yet wired because effect-specific host parameter conversion and C++ pipeline dispatch are still incomplete.
- The C++ callback pipeline does not yet implement the JS preview LRU cache, cooperative cancellation/yield scheduling, and all adaptive backdrop/text emission nuances.
- No Windows/MSVC + After Effects SDK build or `.aex` artifact has been produced in this environment.
