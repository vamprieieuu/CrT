# Preset gallery interaction update — 2026-11-29

## Implemented in the native AE Drawbot panel

- Pointer hover is tracked through the Effect Controls custom-UI cursor event.
- The hovered thumbnail eases over six bounded idle-event redraw steps into a lifted state (up to 2.5 px) and scales up by 10%.
- A soft shadow and low-intensity highlight reinforce the lifted state; the cursor changes to a hand.
- The hovered preset name is shown in the gallery header.
- A single click selects a different preset and loads its source defaults, producing the live AE preview.
- A double-click confirms the selected preset with a persistent accent underline.
- Re-clicking the already selected preset does not reset its edited controls.
- Redraw invalidation uses PFAppSuite4 through the SDK AEGP_SuiteHandler implementation, now linked by CMake.

## Host behavior note

After Effects evaluates an effect as soon as its selected parameters change. Therefore, the first click is the live preview in the native effect stack; the second click is an explicit visual confirmation state, not a second render/apply operation. This avoids falsely presenting AE as if it had Photoshop's Apply/Remove workflow.

## Validation

- Portable Release CTest: 7/7 passed.
- ASan + UBSan CTest: 7/7 passed.
- Adapter structure validator checks hover/cursor/idle animation, scale, single-click preview, double-click confirmation, suite-handler linkage, and render dispatch.
- Windows/MSVC compilation and live AE 2023 interaction remain unverified in this Linux environment.
