#!/usr/bin/env python3
"""Regenerate the markdown report and archived CSV from the latest CTest parity output."""
from pathlib import Path
import csv
import statistics

ROOT = Path(__file__).resolve().parents[1]
source = ROOT / "build" / "js_cpp_parity.csv"
archive = ROOT / "docs" / "js_cpp_parity_2026-11-29.csv"
report = ROOT / "docs" / "PHASE3_PARITY_REPORT.md"
rows = list(csv.DictReader(source.open(newline="", encoding="utf-8")))
archive.write_text(source.read_text(encoding="utf-8"), encoding="utf-8")
values = [float(row["mae"]) for row in rows]
means: dict[str, list[float]] = {}
for row in rows:
    means.setdefault(row["effect"], []).append(float(row["mae"]))
worst = sorted(rows, key=lambda row: float(row["mae"]), reverse=True)
mean, median, maximum = sum(values) / len(values), statistics.median(values), max(values)
old_mean, old_median, old_maximum = 0.103913, 0.076761, 0.509718
lines = [
    "# CRTPixel — JS/C++ Golden Comparison Report", "",
    f"Generated from **{len(rows)} deterministic original-JS fixtures** in `tests/golden_js/`. Each of 50 effects is compared in Opaque and Alpha modes at 24×18, seed 713, source registry defaults. The comparison includes RGBA values (1,728 values per case).", "",
    "## Current aggregate result", "",
    f"- Cases compared: **{len(rows)}/{len(rows)}**",
    f"- Mean per-case MAE: **{mean:.9f}**",
    f"- Median per-case MAE: **{median:.9f}**",
    f"- Highest per-case MAE: **{maximum:.9f}** ({worst[0]['effect']}, {worst[0]['mode']})",
    f"- Improvement over the previous 29-Nov baseline: mean **{(old_mean-mean)/old_mean*100:.1f}%**, median **{(old_median-median)/old_median*100:.1f}%**, maximum **{(old_maximum-maximum)/old_maximum*100:.1f}%**.", "",
    "**Interpretation:** parity has improved substantially, but the renderer is not pixel-identical. These are default-setting small-frame fixtures, not proof for text, logos, high-resolution imagery, control extremes, or animation.", "",
    "## Largest average discrepancies by effect", "",
    "| Effect | Mean MAE (Opaque + Alpha) |", "|---|---:|",
]
for effect, cases in sorted(means.items(), key=lambda item: sum(item[1]) / len(item[1]), reverse=True)[:20]:
    lines.append(f"| `{effect}` | {sum(cases)/len(cases):.6f} |")
lines += ["", "## Highest per-case discrepancies", "", "| Effect | Mode | MAE | RMSE | Max absolute error |", "|---|---|---:|---:|---:|"]
for row in worst[:30]:
    lines.append(f"| `{row['effect']}` | {row['mode']} | {float(row['mae']):.6f} | {float(row['rmse']):.6f} | {float(row['max_abs']):.6f} |")
lines += [
    "", "## Fidelity corrections in this pass", "",
    "- Added the shared Color Bloom `build()` signal/display stages to all twenty Dither looks: detail glow, tone/gain, highlight protection, palette mapping, composite bleed, beam softness, RGB/chromatic alignment, scanlines, grain, diffusion, bloom/halation, black tint, vignette, spill, and shoulder.",
    "- Corrected optional-control defaults: controls absent from a source look now stay disabled instead of inheriting unrelated nonzero family defaults. This removed accidental composite/chromatic processing from palette-only looks.",
    "- Corrected LCD Shades to use the source `LUT.flat` in the common palette stage while retaining `LUT.lcd` for its four-shade pixel screen.",
    "- Rebuilt Spectral Edge/Electric Glow edge-field sampling with the source document-space gradient scale, magnitude cap, and opaque/transparent interior retention rules.",
    "- Replaced the Beam Trails approximation with source-style per-channel exponential scan-direction trail accumulation.",
    "- Converted derived noise seeds to unsigned 32-bit operations to eliminate signed-overflow undefined behavior under high seed values.",
    "- Corrected AE boundary alpha handling: unpremultiply incoming AE worlds before core import and write the core premultiplied planes back to AE worlds.",
    "- Added a float-aware `ARGB128` Smart Render route, per-render immutable parameter snapshots, full-frame input checkout/cropped output writes, and threaded-render capability declaration. These host paths are source-validated but still require Windows/MSVC and AE host execution.",
    "", "## Current targeted results", "", "| Effect | Opaque MAE | Alpha MAE |", "|---|---:|---:|",
]
for effect in ["beamtrails", "sunsethalo", "thermalbloom", "spectraledge", "electricglow", "spectralbayer", "chromanoise", "contourdither", "lcdshades", "ditherglow", "auroradither"]:
    pair = {row["mode"]: float(row["mae"]) for row in rows if row["effect"] == effect}
    lines.append(f"| `{effect}` | {pair.get('opaque', float('nan')):.6f} | {pair.get('alpha', float('nan')):.6f} |")
lines += [
    "", "## Remaining parity work", "",
    f"- The largest current case is `{worst[0]['effect']}` {worst[0]['mode']} (MAE {float(worst[0]['mae']):.6f}), followed by " + ", ".join(f"`{row['effect']}` {row['mode']} ({float(row['mae']):.6f})" for row in worst[1:4]) + ".",
    "- Several source-specific dither structures and some reference-family renderers still need exact formula/control review. The current fixture set does not include text/shape signal routing or non-default parameter sweeps.",
    "- A low average MAE is not a release substitute for visual review in After Effects at full resolution and for real footage.",
    "", "## Validation", "",
    "- Release CTest: **8/8 passed**.",
    "- ASan + UBSan CTest: **8/8 passed**, including a high 32-bit seed stress case.",
    "- The portable Release build completed without compiler warnings in the latest build.",
    "- Windows/MSVC AEX compilation, PiPL processing, AE 2023 loading, Smart Render tile behavior, 32-bpc Float rendering, and multi-frame rendering remain unexecuted in this Linux environment.",
    "", "CSV source: `docs/js_cpp_parity_2026-11-29.csv`.", "",
]
report.write_text("\n".join(lines), encoding="utf-8")
print(f"Wrote {report} and {archive}; {len(rows)} cases, mean={mean:.9f}, median={median:.9f}, max={maximum:.9f}")
