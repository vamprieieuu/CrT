# CRTPixel native After Effects custom UI

The native AE adapter now contains a Drawbot-based Effect Controls panel built from the original CRTPixel catalog and the original `icons/fx/*.jpg` previews.

## UI behavior

- All 50 original image previews are visible at once in the original-style 7-column thumbnail grid. Clicking any thumbnail selects that effect.
- Clicking a preview selects that effect and restores that effect's source-defined defaults.
- The selected effect's original section names and ordered controls are displayed below the gallery.
- All 1,564 catalog control instances map to 182 typed native AE parameter slots. The `structure` ID has separate slider/select slots because the source uses both types.
- Slider ranges, steps, units, defaults, dropdown choices, and color defaults are per-effect metadata from `catalog/effects.catalog.json`.
- Sliders support click and drag; select controls open a compact options list; color controls open the full Windows color picker.
- Underlying AE parameters are hidden from Effect Controls (`PF_PUI_NO_ECW_UI`) but remain native/keyframeable in the Timeline. The custom panel itself is the Effect Controls UI. Selecting another thumbnail loads that effect’s catalog defaults; independently remembering unsaved edits for every effect is not implemented yet.
- The image data is compiled into `src/ae/generated/fx_thumbnails.hpp` as 46x26 RGB buffers; no external image files are required at runtime.

## Build requirements

- Windows x64, Visual Studio 2022/MSVC, CMake, and the bundled After Effects 2023 SDK under `extern/AfterEffectsSDK/Examples`.
- `tools/build_windows.ps1` builds the `.aex`, runs tests, and copies `CRTPixel.aex` to the project root.
- The custom UI uses Adobe Drawbot suites, the AE app suite for redraw invalidation, the SDK `AEGP_SuiteHandler.cpp`, and the Windows common color dialog (`comdlg32`).

## Host-specific differences

- After Effects already applies/removes an effect through its native effect stack, so Photoshop’s Apply/Remove buttons are not duplicated inside the plugin.
- The Photoshop Layer/Visible Composite source toggle is not exposed: this adapter processes the AE layer to which the effect is applied. Full-comp composite acquisition would require a separate AEGP render path.
- The gallery/control layout is redrawn for AE’s Effect Controls panel; it follows the source’s 7-column thumbnail concept and uses the same source control definitions, but it is not a pixel-for-pixel Photoshop UI clone.

## Validation boundary

Portable tests validate all generated catalog metadata, image buffers, and core renderers. The current execution environment is Linux, so the Windows/MSVC plug-in target and live After Effects UI interaction have not been compiled or exercised here. The final host validation still needs the Windows build and an AE 2023 load/render check.
