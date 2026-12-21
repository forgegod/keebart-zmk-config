# Sharp MIP Display Art Asset Pipeline

This directory holds source art conventions and documentation for custom
`sharp_mip` (160×68 nice!view-compatible) peripheral widget artwork converted
with [`scripts/convert_display_art.py`](../../scripts/convert_display_art.py).

## Target Descriptor Contract

Generated C files match [`boards/shields/sharp_mip/widgets/art.c`](../../boards/shields/sharp_mip/widgets/art.c)
for LVGL 8:

- Color format: `LV_IMG_CF_INDEXED_1BIT`
- Source canvas: `68×140` portrait PNG (or PBM `P1`/`P4`)
- Physical descriptor: `.header.w = 140`, `.header.h = 68`
- Row stride: `ceil(140 / 8) = 18` bytes (MSB-first; low 4 padding bits zeroed)
- Flash payload per frame: `8` bytes palette + `18 × 68 = 1,224` bytes pixels = **`1,232` bytes** (`.data_size = 1232`)
- Polarity switch: `#if CONFIG_SHARP_MIP_WIDGET_INVERTED` swaps index 0 and index 1
- Rotation switch: `#ifdef CONFIG_SHARP_MIP_ROTATE_180` emits the 180°-rotated buffer alongside the normal buffer (only one branch is compiled into firmware)

## Orientation Mapping

Author source images upright in portrait `68×140` (`px ∈ [0, 67]`, `py ∈ [0, 139]`):

- Normal (`#else`): rotated 90° CW (`N[y][x] = P[139 - x][y]`), placing portrait top (`py = 0`) at `x = 139` next to the status area.
- Rotated (`#ifdef CONFIG_SHARP_MIP_ROTATE_180`): rotated 90° CCW (`R[y][x] = N[67 - y][139 - x] = P[x][67 - y]`).

## Flash Budget

Each frame compiles **1,232 bytes** of palette + pixel data (plus `~12` bytes
for `lv_img_dsc_t` on 32-bit targets):

| Frames | Palette + Pixel Flash |
| --- | --- |
| 1 | 1,232 B (1.20 KiB) |
| 4 | 4,928 B (4.81 KiB) |
| 8 | 9,856 B (9.62 KiB) |
| 16 | 19,712 B (19.25 KiB) |

## Usage

Run the built-in self-test (no external dependencies required):

```sh
python3 scripts/convert_display_art.py --self-test
```

Report exact per-frame and total flash usage without writing output files:

```sh
python3 scripts/convert_display_art.py --name my_art --frames frame0.png frame1.png --report
```

Convert a single `68×140` portrait PNG to an LVGL 8 C source file:

```sh
python3 scripts/convert_display_art.py --name my_art --frames my_art.png --out my_art.c
```

Convert with Floyd-Steinberg dithering (requires Pillow; falls back to threshold
without Pillow) and export deterministic 1-bit SVG previews decoded directly
from the packed C-array bits:

```sh
python3 scripts/convert_display_art.py \
  --name my_anim \
  --frames frame0.png frame1.png \
  --dither floyd-steinberg \
  --out my_anim.c \
  --preview previews/
```

Add `--resize` to scale non-`68×140` inputs, `--invert` to swap black/white
polarity, `--preview-format png` for 1-bit PNG previews, or `--no-pil` to force
the pure-stdlib PNG/PBM path.

## Provenance & Scope

- `scripts/convert_display_art.py` is original MIT-licensed code using Python 3
  stdlib (with optional Pillow support). Do not copy external scripts or artwork
  without a verified compatible license.
- `boards/shields/sharp_mip/widgets/art.c` is untouched by this asset pipeline.
