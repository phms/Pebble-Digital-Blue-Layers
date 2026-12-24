# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

A single Pebble **watchface** ("Digital Blue Layers"), a 2016 face rebuilt from screenshots after the
source was lost. All logic is in [src/c/main.c](src/c/main.c). It targets **all 7** Pebble platforms
from one codebase and one `pebble build`.

## Environment / commands

`~/.local/bin/pebble` is a symlink into a venv, `~/.pebble-venv-5.5.1` (pebble-tool 5.5.1, SDK 4.44; this
SDK needs pebble-tool 5.1.0 or later). If it isn't found: `export PATH="$HOME/.local/bin:$PATH"`.

- Build all platforms → `build/Pebble-Digital-Blue-Layers.pbw`: `pebble build`
- Run one platform in the emulator: `pebble install --emulator <emery|basalt|chalk|aplite|diorite|flint|gabbro>`
- Capture a screenshot (does NOT create dirs — `mkdir -p` first): `pebble screenshot --no-open --emulator <p> out.png`
- Screenshot every platform (~75 s, handles the kill between platforms): `pebble screenshot --all-platforms --no-open`. It reuses an existing `.pbw`, so build first; output goes to `./screenshots/` (gitignored).
- "App install succeeded" does not prove the face is showing: a saved emulator profile can keep another watchface active. Look at the image; if it is wrong, use a throwaway profile (not logged in, so don't publish from that shell):
  ```bash
  export XDG_DATA_HOME=$(mktemp -d); mkdir "$XDG_DATA_HOME/pebble-sdk"; ln -s ~/.local/share/pebble-sdk/SDKs "$XDG_DATA_HOME/pebble-sdk/"
  ```
- **Always `pebble kill` between platforms** — installing onto a running emulator lands on the launcher or shows stale state, which looks like a crash but isn't.
- `libsndio7` is missing (apt needs a password) but the emulator runs fine without it.
- After bumping `version` in `package.json`, run `pebble clean` before `pebble build` — the build caches the pbw metadata and otherwise keeps the old `versionLabel`.
- Test the Timeline Quick View / unobstructed-area handling: `pebble emu-set-timeline-quick-view on --emulator <p>`. aplite/chalk don't render the peek in the emulator; **aplite has no Quick View at all** (the API is a compile-time no-op — `unobstructed_area_service_subscribe` expands to nothing).
- `pebble emu-bt-connection` does **not** fire the connection handlers on emery/flint/gabbro, and on the older platforms it cuts the tool off from the emulator (every later command fails). To exercise BT logic in the emulator, temporarily drive `bt_handler` from an accel-tap (`pebble emu-tap`) subscription; for a BT-icon screenshot, temporarily force the overlay to draw.
- Emulators can run in parallel (4 at a time is fine) if each has its own `TMPDIR` and `XDG_DATA_HOME`; `pebble kill` then only stops that one. With the default `TMPDIR` it kills every emulator, including ones another session is using.

There are no tests; verification is visual — screenshot the emulator and compare against
`archive/v2.0-2016/screenshot-*.png` (the originals: basalt, chalk, classic) with the Read tool.
For the other platforms, compare against `store/screenshots/`.

## Platforms and color depth

`aplite`, `diorite`, `flint` render **1-bit B&W** here (flint/Core 2 Duo is monochrome despite some
docs calling it color). `basalt`, `chalk`, `emery`, `gabbro` are 64-color. `chalk`/`gabbro` are
**round**; the rest are rectangular. Per-platform behavior in `main.c` uses `PBL_IF_RECT_ELSE`
(center + lift text on round) and `#ifdef PBL_BW` (the black legibility panel behind the clock).

## Background image pipeline (the non-obvious part)

Backgrounds are crops of a 1920×1535 wallpaper that is **deliberately not in this repo or its history**
(its license is unknown). Never commit it; ask the owner for the file if a new crop is needed. The
critical facts:

- **The 2016 crops are horizontally MIRRORED** relative to the wallpaper. Any new crop must be
  `FLIP_LEFT_RIGHT`ed before resize, or it won't match. Boxes (x, y, w, h) in the wallpaper:
  basalt `778,694,720,840` · emery `778,694,720,821` · chalk and gabbro `698,634,888,888`.
- Recipe (reproduces emery/gabbro exactly): crop → flip → resize `LANCZOS` →
  `quantize(palette=<.act>, dither=FLOYDSTEINBERG)`.
- **Feed the build pre-quantized images, not smooth RGB.** The SDK's auto-quantization bands badly;
  quantize yourself first. Color platforms use the existing `assets/basalt.png`/`chalk.png` and the
  FS-dithered `assets/emery.png`/`gabbro.png`, all quantized to the palette in
  `assets/pebble_colors_64.act` (the standard Pebble 64-color palette). B&W platforms use
  `resources/images/background-bw.png`, a **Floyd–Steinberg 1-bit** version of `assets/basalt-original.png`
  (`.convert("RGB").convert("L").convert("1")`; skipping the `L` step gives a different dither).
- `assets/` holds the **sources**; the build only ever reads
  `resources/images/background-*.png`, which are copies of `assets/<platform>.png` (except
  `background-bw.png`). Requantize in `assets/`, then copy across.
- Which file goes to which platform is wired per-resource via `targetPlatforms` in
  [package.json](package.json), all under one resource id `IMAGE_BACKGROUND`.
- Image tooling (numpy/Pillow) is not installed system-wide; use a venv. Pillow-only work uses the
  system `pillow`.

## main.c structure

One file, ~330 lines, no headers. Layer stack bottom-up: background `BitmapLayer`
(`GCompOpSet`) → `s_panel_layer` (B&W only) → shadow text → time/date text →
`s_overlay_layer` (the BT rune, drawn procedurally by `draw_bt_glyph` on a 2:3 grid so it
scales per platform). **Every text layer is paired with a black shadow layer offset +1/+1** —
that is what keeps white text readable over the art on color screens.

`window_load` is the layout: three mutually exclusive branches (`PBL_ROUND`, then `PBL_BW`,
then color-rectangular) each set `left/width/time_y/date_y/align`, with a separate
`EMERY || GABBRO` branch for the bigger fonts. The constants are **glyph metrics measured
against the 2016 screenshots** (the comments name each offset) — swapping a font invalidates
all of them.

`reposition_time` is the only thing that moves a layer after load: it lifts the clock above a
Quick View peek, driven by `unobstructed_change`, and never below `s_time_rest_y`.

## Watchface conventions

- Fonts are **native only** (no embedded TTF): time = `FONT_KEY_LECO_42_NUMBERS`,
  date = `FONT_KEY_GOTHIC_14_BOLD`. Verified by pixel-overlap against the originals — don't swap
  without re-checking against `archive/v2.0-2016/`. Exception: emery/gabbro use
  `LECO_60_NUMBERS_AM_PM` (LECO's only larger size) + `GOTHIC_18_BOLD`.
- Tick uses `MINUTE_UNIT` (battery). Do not switch to `SECOND_UNIT`.
- The clock rises just above a Timeline Quick View peek (unobstructed-area service); the B&W panel and the
  round-platform date hide while a peek is showing.
- The BT-disconnect alert is an **icon only, with no vibration** (removed in 3.1.0 on purpose). It is debounced 60s (`BT_ALERT_DELAY_MS`, [src/c/main.c](src/c/main.c))
  via a one-shot `AppTimer` to swallow momentary drops. Note `pebble_app_connection_handler` reports the
  **companion-app session**, not the BT radio — the SDK exposes no raw-link event — so a phone app killed
  by battery optimisation is indistinguishable from a real disconnect and can outlast any debounce.
- Permissions: the pbw is built as `manifestVersion` 2 (the SDK default), where an app only gets what it
  declares in `usesPermissions`. This face declares nothing because it has no phone-side JavaScript,
  health, microphone or companion app; the connection service needs no permission. Adding any of those
  means declaring it (guide: developer.repebble.com/guides/plugins/preview, "Permissions").
- The original UUID (`5b6a8881-…`) is intentionally kept so a store update stays the same app.

## App Store (repebble)

- **Release notes are always written in English**: they are store-facing copy for an international
  audience.
- To publish a tested build as it is: `pebble publish --non-interactive --pbw build/Pebble-Digital-Blue-Layers.pbw --release-notes "…"`.
  It goes live at once, with no emulator run and no change to the store screenshots.
- The `pebble publish` CLI **force-publishes** (`isPublished` is hardcoded true). To deploy an
  **unpublished draft**, POST directly to `POST https://appstore-api.repebble.com/api/dashboard/apps/{app_id}/releases`
  (multipart: `version`, `releaseNotes`, `isPublished=false`, file `pbwFile`) using `~/.pebble-venv-5.5.1/bin/python`
  (has `pebble_tool` + `requests`) and a Firebase token from
  `pebble_tool.account.get_account(auth_provider="firebase").get_access_token()`.
- app_id is `5778658266202a65ab000225`. The releases endpoint **cannot reuse a version** — bump
  `package.json` `version` for every release. Screenshots are app-level and persist across releases
  (multipart field `screenshots_<platform>`, filename must start `<platform>_`; `replaceScreenshots=true` to swap).
- A release, once created, **cannot be edited via the API**: there is no PATCH/PUT on
  `.../releases/{release_id}` (404), `GET .../releases` is 405, and re-POSTing the same version is
  rejected (`400 Version X already exists`). The app-level route `PATCH /api/dashboard/apps/{app_id}`
  does exist but rejects the Firebase bearer token (401) — it needs a web-dashboard session. So fixing
  release notes means editing them in the dashboard UI, or shipping a new version.
- The live/public version is the newest **published** release; `latest_release` in `/api/v1/developer/me`
  is just the newest release, published or not (drafts included).

## Repo layout

- `archive/v2.0-2016/` — original binaries, screenshots, store listing (reference, don't edit).
- `store/` — store description, banner, icons and screenshots. The banner (720×320) can only be uploaded in
  the web dashboard, once per platform; its background is original art, not the wallpaper. Screenshot names start with `<platform>_`, as the
  store requires.
- `.claude/skills/pebble-watchface/` — third-party Pebble skill (coredevices/pebble-watchface-agent-skill).
  Local only and gitignored: it has no license, so never commit it.

License: PolyForm Noncommercial 1.0.0 for the code (`LICENSE.md`); it does not cover the images.

Language: everything in this repo is in **English**, `README.md` included. `README.pt-BR.md` is its
Brazilian Portuguese translation; change both together.
