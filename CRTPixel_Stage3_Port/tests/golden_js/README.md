# Original JavaScript golden frames

100 deterministic fixtures: 50 effects × 2 source modes (`opaque`, `alpha`).
Each `.crtpix` file has a 16-byte header (`CRTPXG01`, little-endian width/height), followed by planar-per-pixel RGBA float32 samples in RGBA order. `manifest.json` records SHA-256 for every fixture.

Validate with `node tools/validate_js_golden.js tests/golden_js` or CTest. Regenerate with:

```sh
node tools/generate_js_golden.js /path/to/original/CRTPixel/src tests/golden_js
```

These frames are reference baselines. The project does not yet run an automated C++-versus-JS numeric comparison for every effect; see `docs/PHASE3_PORT_STATUS.md`.
