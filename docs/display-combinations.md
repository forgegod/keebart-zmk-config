# Display Combinations and Fork License Audit

Audit record and baseline guide for `boards/shields/sharp_mip/` display presets, animations, and custom central widgets targeting Keebart split keyboards.

## Current Baseline

The checked-out shield at `boards/shields/sharp_mip/` drives a 160x68 Sharp Memory-in-Pixel (`sharp,ls0xx`) panel in portrait orientation on ZMK `v0.3` with LVGL 8 (`LV_COLOR_DEPTH_1`, 1-bit indexed bitmaps via `LV_IMG_CF_INDEXED_1BIT`):

- **Existing artwork:** `balloon` and `mountain` in `boards/shields/sharp_mip/widgets/art.c`, each `140x68` pixels (`data_size = 1232` bytes per image, `2464` bytes combined).
- **Current selection behavior:** `boards/shields/sharp_mip/widgets/peripheral_status.c` supports Kconfig-selected presets (`RANDOM_BOOT` default using `art_pool[sys_rand32_get() % ARRAY_SIZE(art_pool)]`, `MOUNTAIN`, `BALLOON`, and `URCHIN_LOOP` via `lv_animimg`).
- **Wired Kconfig options:** `CONFIG_SHARP_MIP_WIDGET_STATUS`, `CONFIG_SHARP_MIP_WIDGET_INVERTED`, `CONFIG_SHARP_MIP_ROTATE_180`, `CONFIG_SHARP_MIP_DISPLAY_PRESET_{RANDOM_BOOT,MOUNTAIN,BALLOON,URCHIN_LOOP}`, and `CONFIG_SHARP_MIP_ART_DURATION_MS` (available with `URCHIN_LOOP` or `SHARP_MIP_RUNTIME_ART_ANIM`, range `300..600000`, default `9600` ms) in `boards/shields/sharp_mip/Kconfig.defconfig`.
- **Unimplemented manifest candidates (`implemented: false`):** `slideshow_hammerbeam` (`cleared: false`, personal consent to GPeye only; not in Kconfig choice) and `central_bongo_cat` (deferred; `CONFIG_SHARP_MIP_CENTRAL_BONGO_CAT` not yet defined in Kconfig).
- **Machine-readable manifest:** [presets.json](../boards/shields/sharp_mip/presets.json) (`schemaVersion: 1`).

## Forgegod Fork License Audit (15 Forks)

All HEAD commit SHAs, default branches, and root license files below were inspected read-only via `gh api` on 2026-12-21.

| Fork | Default branch | HEAD commit SHA | Root LICENSE | Copyright notice (root LICENSE) | Reuse policy and audit notes |
| --- | --- | --- | --- | --- | --- |
| `forgegod/GPeye-urchin-peripheral-animation` | `main` | `8b79464acfa8bb4c668e53049ad28b57889f2fe1` | MIT | `Copyright (c) 2024 GPeye` | Code and frames MIT-licensed (root `LICENSE`). **Cleared & integrated** as `anim_urchin_loop` (`corro01`–`corro12`); full MIT text in `THIRD_PARTY_NOTICES.md`. |
| `forgegod/GPeye-hammerbeam-slideshow` | `main` | `9c16436efa4c87d19e2e4558927969c7ddd5851d` | MIT | `Copyright (c) 2024 GPeye` | Code MIT-licensed. **Not copied** (`cleared: false`, `implemented: false`): upstream README states Hammerbeam granted consent to GPeye personally rather than a general redistribution license; flash budget ~36,960 B. |
| `forgegod/M165437-nice-view-gem` | `main` | `0a50fe209d929c916c5664c6affd0f4977c6b012` | MIT | `Copyright (c) 2024 Michael Schmidt-Voigt` | Code MIT-licensed. Retain copyright/license notice if adapting code; audit bundled imagery separately. |
| `forgegod/YousefHadder-corne-zmk` | `master` | `68260d09a3b4bc00299302fc0ca411d1c6193e90` | **None** (404) | — | **Reference only — do NOT copy verbatim.** No root `LICENSE` file present (root contains `.github`, `.gitignore`, `README.md`, `assets`, `boards`, `build.yaml`, `config`, `keymap.md`, `scripts`, `tests`, `zephyr`). |
| `forgegod/dsifry-nice-view-mod` | `main` | `5f328cce749b2760cb61dcac30db29432685af69` | MIT | `Copyright (c) 2024 GPeye` | Code MIT-licensed. LVGL 8 68x40 Bongo Cat sprites candidate for `central_bongo_cat`; audit sprite provenance/artwork separately before copying. |
| `forgegod/mctechnology17-zmk-nice-oled` | `main` | `84a98807fd97f8930859d1eb633966aaec17b72a` | MIT | `Copyright (c) 2024 Marcos Chow Castro` | Code MIT-licensed. Retain copyright/license notice if adapting code; audit OLED artwork/sprites separately before copying. |
| `forgegod/whoop-t-nice-shield-collection` | `main` | `dbc1905443170cf275fd1c7726b31f33d3fd0107` | **None** (404) | — | **Link index only — do NOT copy verbatim.** No root `LICENSE` file present (root contains `README.md` only). |
| `forgegod/englmaxi-zmk-dongle-display` | `main` | `2bb333f87136d33e94a49d86236ed9ec254a8060` | MIT | `Copyright (c) 2024 Maximilian Engl` | Code MIT-licensed. Reference/adapt dongle display widgets with attribution; audit icons/sprites separately. |
| `forgegod/infely-nice-view-battery` | `main` | `a9ebccd6309e21525577dc35fea4eb107bda7cd1` | MIT | `Copyright (c) 2024 Oleksandr Vasyliev` | Code MIT-licensed. Battery widget reference/candidate with attribution; verify any icon assets separately. |
| `forgegod/kevinpastor-nice-view-elemental` | `main` | `69c2ecd56b0b870ddb94b79110ef5a2152ca4a3a` | MIT | `Copyright (c) 2024 Kevin Pastor` | Code MIT-licensed. Retain copyright/license notice if adapting code; audit elemental artwork separately before copying. |
| `forgegod/mctechnology17-zmk-dongle-display-view` | `main` | `cb714be6121d961b184b7c11025803881d4a4e3a` | MIT | `Copyright (c) 2024 Marcos Chow Castro` | Code MIT-licensed. Dongle display view reference/candidate with attribution; audit icons/sprites separately. |
| `forgegod/whoop-t-nice-shield-base` | `main` | `87d48f7006ed33eae6132947ccff82fa5f5cc15c` | MIT | `Copyright (c) 2025 whoop-t` | Code MIT-licensed. Base shield helper patterns; retain notice if adapting code. |
| `forgegod/zzeneg-zmk-nice-view-hid` | `main` | `9bee6b9dec38a22b428cdc55274ea36e6e8b7ddf` | **None** (404) | — | **Raw HID telemetry reference only — do NOT copy verbatim.** No root `LICENSE` file present (root contains `.github`, `CMakeLists.txt`, `Kconfig`, `README.md`, `boards`, `build.yaml`, `config`, `include`, `src`, `zephyr`). |
| `forgegod/GPeye-mario-peripheral-animation` | `main` | `1aa3950d6c86b4240b3f79d06bdbb04c5d920711` | MIT | `Copyright (c) 2024 GPeye` | **Code pattern only.** Root `LICENSE` is MIT, but animation sprites depict copyrighted game IP — do NOT copy or redistribute Mario sprites. |
| `forgegod/Ziembski-nice-view-press-start` | `main` | `6892f92550d3eecd1d6c8b441f4c441b2e5ec1d4` | MIT | `Copyright (c) 2025 Ziembski` | Code MIT-licensed. **Verify sprite/font copyrights separately** before copying any bitmap art or font files. |

## Policy Summary

- **Cleared (`cleared: true`):** Existing repository assets (`balloon` and `mountain` in `boards/shields/sharp_mip/widgets/art.c`, MIT © 2023 Collin Hodge / The ZMK Contributors) plus `anim_urchin_loop` (`corro01`–`corro12` in `boards/shields/sharp_mip/widgets/art_urchin.c`, MIT per root `LICENSE` of `GPeye-urchin-peripheral-animation`; full text in `THIRD_PARTY_NOTICES.md`).
- **MIT forks with artwork pending audit (`cleared: false`):** Code reuse requires preserving upstream MIT license headers, while bitmap frames, sprites, and fonts require an explicit provenance check before copying into this repository.
- **No root LICENSE (`YousefHadder-corne-zmk`, `whoop-t-nice-shield-collection`, `zzeneg-zmk-nice-view-hid`):** Treat strictly as reference/index material; do not copy code or assets verbatim.
- **Third-party IP (`GPeye-mario-peripheral-animation`, `Ziembski-nice-view-press-start`):** Never ship copyrighted game sprites. Use only the animation/timer code pattern from `GPeye-mario-peripheral-animation`, and clear sprite and font licenses separately for `Ziembski-nice-view-press-start`.

## Preset Manifest and Display Slot Coordinates

`boards/shields/sharp_mip/presets.json` declares:

- **Hardware capability:** `sharp_mip`, `160x68`, portrait, split-capable, rotation `[0, 180]`, ZMK `v0.3`, LVGL `8`.
- **Keyboard `x_displays` slot coordinates:**
  - `corne_choc_pro` (`default_layout`): central `(x=6.12, y=0.78, w=0.74, h=1.76)`, peripheral `(x=8.12, y=0.78, w=0.74, h=1.76)`, `replaces_positions: [6, 7, 20, 21]`, `rotation_deg: 0`.
  - `corne_choc_pro` (`five_col_layout`): shifted `-1.0` on `x` — central `(x=5.12, y=0.78, w=0.74, h=1.76)`, peripheral `(x=7.12, y=0.78, w=0.74, h=1.76)`, `replaces_positions: [5, 6, 17, 18]`, `rotation_deg: 0`.
  - `sofle_choc_pro` (`default_layout`): central `(x=6.12, y=0.78, w=0.74, h=1.76)`, peripheral `(x=8.12, y=0.78, w=0.74, h=1.76)`, `replaces_positions: []`, `rotation_deg: 180`.
  - `piantor_pro_bt`: `verified: false` (pending live photo verification).
- **Presets:** 4 cleared presets (`random_boot_balloon_mountain`, `static_mountain`, `static_balloon`, `anim_urchin_loop`) and 2 candidate presets kept `cleared: false` (`slideshow_hammerbeam`, `central_bongo_cat`). All presets require LVGL 8, support `CONFIG_SHARP_MIP_WIDGET_INVERTED`, and require reflashing.

## Artwork clearance status (2026-12-21)

- **`anim_urchin_loop` (`corro01`–`corro12`):** **Cleared & integrated** in `boards/shields/sharp_mip/widgets/art_urchin.c` (compiled on the peripheral for the loop preset or runtime animation). Source file header in `forgegod/GPeye-urchin-peripheral-animation` (`8b79464acfa8bb4c668e53049ad28b57889f2fe1`) carries `SPDX-License-Identifier: MIT` (`Copyright (c) 2023 Collin Hodge`, `Copyright (c) 2023 The ZMK Contributors`), and the repo root `LICENSE` grants MIT under `Copyright (c) 2024 GPeye` (full MIT text preserved in `THIRD_PARTY_NOTICES.md`). 12 × 1232 B = 14,784 B. Default total animation duration: `9600` ms (`CONFIG_SHARP_MIP_ART_DURATION_MS`).
- **`slideshow_hammerbeam` (30 slides):** **Not copied directly** (`cleared: false`). Upstream README states Hammerbeam granted consent to GPeye personally rather than a general open redistribution license; use the forked west module `forgegod/GPeye-hammerbeam-slideshow` directly or obtain explicit redistribution clearance before copying.
- **`central_bongo_cat` (`bongocatart.c`):** Root MIT `LICENSE` verified on `forgegod/dsifry-nice-view-mod` (`5f328cce749b2760cb61dcac30db29432685af69`); central-side `status.c` integration is deferred to a separate slice.

## Runtime Artwork Switcher

Bind `&sharp_mip_art_next` without arguments. The central broadcasts each press via ZMK's `BEHAVIOR_LOCALITY_GLOBAL` split channel. The peripheral changes artwork on `zmk_display_work_q()`.

| Kconfig option | Default | Effect |
| --- | --- | --- |
| `CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH` | `n` | Cycles between balloon (0) and mountain (1). Requires `ZMK_DISPLAY` and `SHARP_MIP_WIDGET_STATUS`. The fixed `SHARP_MIP_DISPLAY_PRESET_URCHIN_LOOP` preset disables switching. |
| `CONFIG_SHARP_MIP_RUNTIME_ART_PERSIST` | `n` | Requires the switcher and `SETTINGS`. Saves the peripheral's one-byte index to `sharp_mip/art/idx` in settings/NVS one second after the last press. |
| `CONFIG_SHARP_MIP_RUNTIME_ART_ANIM` | `n` | Requires the switcher. Adds urchin_loop (2) after mountain. The 12 frames repeat indefinitely with `CONFIG_SHARP_MIP_ART_DURATION_MS` per loop (default 9600 ms). |

A valid saved selection takes priority on boot. Otherwise the preset selects balloon, mountain, or a random choice between the two. A saved index of 2 is ignored when runtime animation is disabled. Boot and restore do not write flash.

- **Devicetree binding:** `boards/shields/sharp_mip/dts/bindings/behaviors/zmk,behavior-sharp-mip-art-next.yaml` (`compatible = "zmk,behavior-sharp-mip-art-next"`, `#binding-cells = <0>`).
- **Opt-in DTSI node:** Use `#include <behaviors/sharp_mip_art_next.dtsi>` in your keymap to load `boards/shields/sharp_mip/dts/behaviors/sharp_mip_art_next.dtsi` and bind the nodelabel `&sharp_mip_art_next`. The declaration `sharp_mip_art_next: art_next` keeps the node name within ZMK v0.3's split BLE limit of 8 characters plus NUL (`ZMK_SPLIT_RUN_BEHAVIOR_DEV_LEN` is 9). Longer names are truncated and fail lookup on the peripheral.

**Physical split BLE sync passed** for non-persistent balloon/mountain switching on the Sofle Choc Pro BT DE (`sofle_choc_pro_de_art`). The operator reported `pass` on [`421ba30`](https://github.com/forgegod/keebart-zmk-config/commit/421ba30). [CI run 51008468635](https://github.com/forgegod/keebart-zmk-config/actions/runs/51008468635) passed 26/26 firmware builds (28/28 jobs).

**Runtime persistence and animation compiled and passed hardware testing** on [`0d2cc59`](https://github.com/forgegod/keebart-zmk-config/commit/0d2cc59). [CI run 51018303121](https://github.com/forgegod/keebart-zmk-config/actions/runs/51018303121) passed 29/29 firmware builds (31/31 jobs) with zero new compiler warnings. The operator reported `pass` on `sofle_choc_pro_de_art_full_right.uf2` (with `sofle_choc_pro_de_art_left.uf2`). Long-term animation battery impact remains unmeasured.

| Target | Enabled flags | FLASH (792 KB) | Δ vs. default | RAM (256 KB) | Δ vs. default |
| --- | --- | ---: | ---: | ---: | ---: |
| `sofle_choc_pro_de_right` | *(all `n`)* | `276,400 B` (`34.08%`) | — | `56,396 B` (`21.51%`) | — |
| `sofle_choc_pro_de_art_right` | `SWITCH=y` | `276,580 B` (`34.10%`) | `+180 B` | `56,412 B` (`21.52%`) | `+16 B` |
| `sofle_choc_pro_de_art_persist_right` | `SWITCH=y, PERSIST=y` | `277,144 B` (`34.17%`) | `+744 B` | `56,508 B` (`21.56%`) | `+112 B` |
| `sofle_choc_pro_de_art_anim_right` | `SWITCH=y, ANIM=y` | `291,888 B` (`35.99%`) | `+15,488 B` | `56,468 B` (`21.54%`) | `+72 B` |
| `sofle_choc_pro_de_art_full_right` | `SWITCH=y, PERSIST=y, ANIM=y` | `292,452 B` (`36.06%`) | `+16,052 B` | `56,556 B` (`21.57%`) | `+160 B` |

*(Historical comparison table from `0d2cc59`. `build.yaml` now ships only the combined `SWITCH=y, PERSIST=y, ANIM=y` edition as `sofle_choc_pro_de_art_right.uf2`. Operator verified `1c57b85` on hardware: `RAISE + G` switches across all 3 themes — balloon, mountain, and 12-frame Urchin loop.)*

## Verification

```bash
python3 -m json.tool boards/shields/sharp_mip/presets.json > /dev/null
node scripts/check-product-records.mjs
```
