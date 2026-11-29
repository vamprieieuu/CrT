# CRTPixel Lite — Native After Effects Port (Phase 3)

C++17 native-port work package for **CRTPixel Lite Plugin V1.0**. The source-derived catalog contains 50 effects, 423 section instances, 1,564 control instances, 182 typed AE parameter slots, and 432 select options. All 50 effect IDs have native renderer entry points.

## Build and test the portable renderer

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
ctest --test-dir build --output-on-failure
```

Release CTest currently passes **8/8**. The ASan + UBSan suite also passes **8/8** with `UBSAN_OPTIONS=halt_on_error=1`.

## Current source-parity results

The CTest golden comparator compares 100 deterministic original-JS fixtures (50 effects × opaque/alpha) at 24×18 using source registry defaults:

- Mean MAE: **0.038809**
- Median MAE: **0.031667**
- Maximum MAE: **0.121279** (`ditherglow`, alpha)

These results are a substantial improvement over the previous baseline, but they do **not** establish pixel identity. Some Dither/reference-family differences remain, and the fixture set does not yet cover full-resolution footage, text, logos, animation, or control extremes. See `docs/PHASE3_PARITY_REPORT.md` and `docs/js_cpp_parity_2026-11-29.csv`.

## After Effects adapter

The Windows x64 AE adapter includes:

- Drawbot preset browser with all 50 embedded thumbnails in a 7-column grid.
- Per-effect source-defined controls and preset selection.
- Legacy 8/16-bpc render fallback.
- Smart Render handlers for ARGB32, ARGB64, and ARGB128 worlds.
- Float color awareness, per-render parameter snapshots, premultiplied-alpha conversion, and threaded-render capability declaration for MFR.

**Important validation boundary:** Smart Render, 32-bpc Float, and MFR are implemented in source and checked by portable/static tests, but have not yet been compiled with Windows/MSVC or run inside After Effects. No `.aex` binary is claimed as built. The final release gate is the Windows GitHub Actions/MSVC build, PiPL processing, and AE 2023 host testing of tile rendering, float output, MFR, save/reopen, and render-queue behavior.

## Windows x64 AEX build

Requirements: Visual Studio 2022 (Desktop C++), Windows SDK, CMake 3.20+, and the staged After Effects SDK 2023.

```powershell
./tools/build_windows.ps1
```

The script builds `crtpixel_ae`, runs the native test targets, and copies the produced binary to the project root as `CRTPixel.aex`. `.github/workflows/windows-aex.yml` performs the same build in GitHub Actions and uploads the AEX artifact.

## Project status

Phase 3 is **not yet release-closed**. The source-side renderer and AE adapter changes are advanced, but remaining golden-frame discrepancies and all Windows/AE host checks must be closed before calling the plugin production-ready. Detailed scope and caveats are in `docs/PHASE3_PORT_STATUS.md` and `docs/AE_BUILD_AND_TEST.md`.
