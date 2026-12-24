# Digital Blue Layers

**English** · [Português (Brasil)](README.pt-BR.md)

A clean digital watchface for Pebble, over a wallpaper of blue layers. First published in 2016,
now rebuilt for all 7 Pebble platforms.

<p>
  <img src="developer_dashboard/v2025/screenshots/basalt%20-%20Time.png" alt="Pebble Time" height="168">
  <img src="developer_dashboard/v2025/screenshots/aplite%20-%20Classic.png" alt="Pebble Classic, black and white" height="168">
  <img src="developer_dashboard/v2025/screenshots/emery%20-%20Time%202.png" alt="Pebble Time 2" height="168">
  <img src="developer_dashboard/v2025/screenshots/gabbro%20-%20Round%202.png" alt="Pebble Round 2" height="168">
</p>

**[Get it on the Pebble Appstore](https://apps.repebble.com/5778658266202a65ab000225)**

## Features

- Time in 12h or 24h format, following the watch setting
- Date with weekday, day and month
- Bluetooth icon and vibration when the phone has been disconnected for 60 seconds, so brief drops
  stay silent
- The clock moves up to stay visible above a Timeline Quick View
- Updates once a minute to save battery

## Platforms

| Platform | Watch | Screen | Color |
|----------|-------|--------|-------|
| aplite | Pebble Classic | 144×168 | Black and white |
| basalt | Pebble Time | 144×168 | 64 colors |
| chalk | Pebble Time Round | 180×180, round | 64 colors |
| diorite | Pebble 2 | 144×168 | Black and white |
| flint | Pebble 2 Duo | 144×168 | Black and white |
| emery | Pebble Time 2 | 200×228 | 64 colors |
| gabbro | Pebble Round 2 | 260×260, round | 64 colors |

Aplite has no Timeline Quick View, so the clock never moves there.

## Build and run

You need the [Pebble SDK](https://developer.repebble.com/sdk/).

```bash
pebble build
pebble install --emulator emery
```

The app is written to `build/Pebble-Digital-Blue-Layers.pbw`. To capture every platform at once into
`screenshots/`:

```bash
pebble screenshot --all-platforms --no-open
```

## Project layout

```
package.json            # app metadata and which background goes to each platform
wscript                 # standard Pebble SDK build script
src/c/main.c            # the whole watchface
resources/images/       # backgrounds the build uses, one per screen type
assets/                 # source wallpaper, its crops and the Pebble 64-color palette
developer_dashboard/    # store material: v2016 (original) and v2025 (this rebuild)
```

## How it was rebuilt

The 2016 source code was lost. This version was rebuilt from the store screenshots and
the source wallpaper.

- **Backgrounds:** basalt and chalk use the 2016 images. Emery and gabbro are new crops of the same
  area of the wallpaper, mirrored like the originals and dithered to the Pebble 64-color palette.
- **Black and white screens:** the background is a 1-bit Floyd–Steinberg dither, with a solid black
  panel behind the clock for legibility, as in the 2016 version.
- **Fonts:** only fonts built into the watch, Leco for the time and Gothic Bold for the date.
- **Same app:** it keeps the 2016 UUID, so it installs as an update to the original.

## Credits

Made by Fabio PhMS.
