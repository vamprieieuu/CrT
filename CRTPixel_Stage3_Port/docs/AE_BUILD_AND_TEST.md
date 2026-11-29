# Windows x64 After Effects build and test

The portable renderer and tests build on Linux/macOS/Windows. The optional `crtpixel_ae` target is a Windows x64 After Effects effect plug-in using the supplied After Effects SDK 2023 headers and PiPL tool.

## Build on Windows

Requirements: Visual Studio 2022 (Desktop development with C++), CMake 3.20+, Windows SDK, and After Effects 2023 or later for host testing.

From a Developer PowerShell opened at the project root:

```powershell
./tools/build_windows.ps1
```

The script configures x64 MSVC, builds the AEX and native tests, runs CTest, and copies the plug-in to the project root as `CrT.aex`.

The workflow `.github/workflows/windows-aex.yml` performs the same Windows build in GitHub Actions and publishes the raw `CrT.aex` as a GitHub Release asset (no ZIP artifact).

## Current adapter scope

- One native effect entry named **CrT**.
- A Drawbot custom Effect Controls panel with all 50 original CRT JPEG thumbnails visible simultaneously in a 7-column grid. Clicking a thumbnail selects the corresponding renderer.
- The selected effect displays its original section order and control order from `catalog/effects.catalog.json`.
- All 1,564 control instances map to 182 typed parameter slots (the source reuses the `structure` ID as both a slider and a select, so those are separate slots).
- Slider ranges, steps, units, defaults, select option keys/labels, and color defaults are loaded per effect. Slider controls support click/drag, selects open an option list, and color controls open the Windows color picker.
- The hidden backing parameters remain native AE parameters and keyframeable in the Timeline; the custom panel is the Effect Controls interface. Selecting another effect loads that effect's source defaults.
- Original thumbnail RGB buffers are embedded in the AEX; no runtime image path or external asset folder is required.
- Legacy `PF_Cmd_RENDER` remains as an 8-bpc / 16-bpc fallback.
- The adapter now advertises `PF_OutFlag2_SUPPORTS_SMART_RENDER`, `PF_OutFlag2_FLOAT_COLOR_AWARE`, and `PF_OutFlag2_SUPPORTS_THREADED_RENDERING`.
- `PF_Cmd_SMART_PRE_RENDER` snapshots the selected effect and its typed controls into per-render immutable state, checks out the source layer, and registers a cleanup callback. `PF_Cmd_SMART_RENDER` dispatches `ARGB32`, `ARGB64`, and `ARGB128` worlds through the matching pixel path.
- The Smart Render path requests the full source frame for effects with spatial dependencies and crops the requested output tile. This avoids tile seams from local blur, dither, and scanline neighborhoods; it should be revisited if AE host tests reveal a source extent/downsample mismatch.
- AE worlds are treated as premultiplied: input is unpremultiplied before the core import, and the core's premultiplied planes are written back. The float route preserves over-range RGB in the non-adaptive/opaque pipeline; adaptive transparent matte output remains bounded by the source-compatible matte model.
- Render callbacks use per-call image buffers and immutable parameter snapshots; no mutable process-global render cache is used. The portable core includes a concurrent deterministic-render test with a high 32-bit seed.

**Validation boundary:** these Smart Render / float / threaded-render paths are implemented and statically checked against the supplied AE 2023 SDK declarations, but have **not** been compiled by Windows/MSVC or executed inside After Effects in this Linux session. The final Windows build, PiPL processing, and AE 2023 tests are mandatory before calling the AEX production-ready. In particular, verify SmartFX tile output dimensions, 32-bpc Float output, MFR determinism, effect switching, project save/reopen, and render-queue output on the host.

## Install

Copy `CrT.aex` to the user's After Effects Plug-ins folder, for example:

`Adobe After Effects 2023/Support Files/Plug-ins/CrT/CrT.aex`

Restart After Effects, add **CrT**, select any thumbnail in the 7-column gallery, adjust the displayed custom controls, and test still frames, alpha footage, 8/16-bpc projects, preview playback, and render queue output. If AE rejects the binary, collect the exact build log and AE version rather than changing the source blindly.


### Parameter-count mismatch root cause and correction

The AE SDK's `PF_Cmd_PARAMS_SETUP` input block already includes the implicit primary layer at parameter index 0. The adapter previously registered another explicit `Input` layer while its parameter-index constants treated index 0 as the implicit source, shifting all later indices and setting `out->num_params` one lower than the SDK's actual add-param call count. The corrected adapter uses the implicit layer at index 0, removes the duplicate `PF_ADD_LAYER`, initializes its count from `in_data->num_params`, and appends only the popup, Drawbot control and hidden parameter slots. The expected total is `1 + 1 + 1 + 182 = 185`.
