# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

A single Pebble **watchface** ("Digital Blue Layers"), a 2016 face rebuilt from screenshots after the
source was lost. All logic is in [src/c/main.c](src/c/main.c). It targets **all 7** Pebble platforms
from one codebase and one `pebble build`.

## Environment / commands

The Pebble CLI is **not on the default PATH**. Every shell that runs `pebble` must first:

```bash
export PATH="$HOME/.local/bin:$PATH"
```

(`pebble` is a symlink to `~/.pebble-venv/bin/pebble`, pebble-tool 5.0.40, SDK 4.33.1.)

- Build all platforms → `build/Pebble-Digital-Blue-Layers.pbw`: `pebble build`
- Run one platform in the emulator: `pebble install --emulator <emery|basalt|chalk|aplite|diorite|flint|gabbro>`
- Capture a screenshot (does NOT create dirs — `mkdir -p` first): `pebble screenshot --no-open --emulator <p> out.png`
- **Always `pebble kill` between platforms** — installing onto a running emulator lands on the launcher or shows stale state, which looks like a crash but isn't.
- `libsndio7` is missing (apt needs a password) but the emulator runs fine without it.

There are no tests; verification is visual — screenshot the emulator and compare against
`developer_dashboard/v2016/screenshot-*.png` (the originals) with the Read tool.

## Platforms and color depth

`aplite`, `diorite`, `flint` render **1-bit B&W** here (flint/Core 2 Duo is monochrome despite some
docs calling it color). `basalt`, `chalk`, `emery`, `gabbro` are 64-color. `chalk`/`gabbro` are
**round**; the rest are rectangular. Per-platform behavior in `main.c` uses `PBL_IF_RECT_ELSE`
(center + lift text on round) and `#ifdef PBL_BW` (the black legibility panel behind the clock).

## Background image pipeline (the non-obvious part)

Backgrounds are crops of `assets/original.jpg` (1920×1535). The critical facts:

- **The 2016 crops are horizontally MIRRORED** relative to the matrix. Any new crop must be
  `FLIP_LEFT_RIGHT`ed before resize, or it won't match. Exact crop boxes are in Claude's memory
  file `blue-layers-crop-geometry`.
- **Feed the build pre-quantized images, not smooth RGB.** The SDK's auto-quantization bands badly;
  quantize yourself first. Color platforms use the existing `assets/basalt.png`/`chalk.png` and the
  FS-dithered `assets/emery.png`/`gabbro.png`, all quantized to the palette in
  `assets/pebble_colors_64.act` (the standard Pebble 64-color palette). B&W platforms use
  `resources/images/bg_bw.png`, a **Floyd–Steinberg 1-bit** version (PIL `.convert("1")`).
- Which file goes to which platform is wired per-resource via `targetPlatforms` in
  [package.json](package.json), all under one resource id `IMAGE_BACKGROUND`.
- Image tooling (numpy/Pillow) is not installed system-wide; use a venv. Pillow-only work uses the
  system `pillow`.

## Watchface conventions

- Fonts are **native only** (no embedded TTF): time = `FONT_KEY_LECO_42_NUMBERS`,
  date = `FONT_KEY_GOTHIC_14_BOLD`. Verified by pixel-overlap against the originals — don't swap
  without re-checking against `developer_dashboard/v2016/`.
- Tick uses `MINUTE_UNIT` (battery). Do not switch to `SECOND_UNIT`.
- The original UUID (`5b6a8881-…`) is intentionally kept so a store update stays the same app.

## Repo layout

- `developer_dashboard/v2016/` — original binaries, screenshots, store listing (reference, don't edit).
- `developer_dashboard/v2025/` — this rebuild's screenshots and store icons.
- `.claude/skills/pebble-watchface/` — the bundled Pebble skill + `samples/` used as reference.

Note: `README.md` is in Brazilian Portuguese (repo policy: READMEs are pt-BR).

## Other agent config

A Gemini CLI config exists at `~/.gemini/settings.json`. To import its importable pieces into Claude
Code, reply `/import` (then `/import --yes=<digest>`); if `/import` isn't available here, run
`claude import` from a terminal.
