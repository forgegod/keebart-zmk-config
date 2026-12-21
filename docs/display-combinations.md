# Display Combinations and Fork License Audit

Audit record and baseline guide for `boards/shields/sharp_mip/` display presets, animations, and custom central widgets targeting Keebart split keyboards.

## Current Baseline

The checked-out shield at `boards/shields/sharp_mip/` drives a 160x68 Sharp Memory-in-Pixel (`sharp,ls0xx`) panel in portrait orientation on ZMK `v0.3` with LVGL 8 (`LV_COLOR_DEPTH_1`, 1-bit indexed bitmaps via `LV_IMG_CF_INDEXED_1BIT`):

- **Existing artwork:** `balloon` and `mountain` in `boards/shields/sharp_mip/widgets/art.c`, each `140x68` pixels (`data_size = 1232` bytes per image, `2464` bytes combined).
- **Current selection behavior:** `boards/shields/sharp_mip/widgets/peripheral_status.c` picks randomly between `&balloon` and `&mountain` on boot using `sys_rand32_get() & 1`.
- **Existing Kconfig options:** `CONFIG_SHARP_MIP_WIDGET_STATUS`, `CONFIG_SHARP_MIP_WIDGET_INVERTED`, and `CONFIG_SHARP_MIP_ROTATE_180` in `boards/shields/sharp_mip/Kconfig.defconfig`.
- **Planned manifest Kconfig options:** `CONFIG_SHARP_MIP_ART_DURATION_MS` and per-preset symbols listed in `boards/shields/sharp_mip/presets.json` are declarative targets for future implementation and are not yet wired into `Kconfig.defconfig`.
- **Machine-readable manifest:** [presets.json](../boards/shields/sharp_mip/presets.json) (`schemaVersion: 1`).

## Forgegod Fork License Audit (15 Forks)

All HEAD commit SHAs, default branches, and root license files below were inspected read-only via `gh api` on 2026-12-21.

| Fork | Default branch | HEAD commit SHA | Root LICENSE | Copyright notice (root LICENSE) | Reuse policy and audit notes |
| --- | --- | --- | --- | --- | --- |
| `forgegod/GPeye-urchin-peripheral-animation` | `main` | `8b79464acfa8bb4c668e53049ad28b57889f2fe1` | MIT | `Copyright (c) 2024 GPeye` | Code MIT-licensed. Candidate for `anim_urchin_loop`; audit artwork separately before copying frames. |
| `forgegod/GPeye-hammerbeam-slideshow` | `main` | `9c16436efa4c87d19e2e4558927969c7ddd5851d` | MIT | `Copyright (c) 2024 GPeye` | Code MIT-licensed. Candidate for `slideshow_hammerbeam`; audit artwork separately and watch flash budget (~36,960 B). |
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

- **Baseline cleared (`cleared: true`):** Only existing repository assets (`balloon` and `mountain` in `boards/shields/sharp_mip/widgets/art.c`, MIT © 2023 Collin Hodge / The ZMK Contributors).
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

- **`anim_urchin_loop` (`corro01`–`corro12`):** **Cleared & integrated** in `boards/shields/sharp_mip/widgets/art_urchin.c` (compiled only via `zephyr_library_sources_ifdef(CONFIG_SHARP_MIP_DISPLAY_PRESET_URCHIN_LOOP ...)`). Source header in `forgegod/GPeye-urchin-peripheral-animation` (`8b79464acfa8bb4c668e53049ad28b57889f2fe1`) carries `SPDX-License-Identifier: MIT` (`Copyright (c) 2023 Collin Hodge`, `Copyright (c) 2023 The ZMK Contributors`, `Copyright (c) 2024 GPeye`). 12 × 1232 B = 14,784 B.
- **`slideshow_hammerbeam` (30 slides):** **Not copied directly** (`cleared: false`). Upstream README states Hammerbeam granted consent to GPeye personally rather than a general open redistribution license; use the forked west module `forgegod/GPeye-hammerbeam-slideshow` directly or obtain explicit redistribution clearance before copying.
- **`central_bongo_cat` (`bongocatart.c`):** Root MIT `LICENSE` verified on `forgegod/dsifry-nice-view-mod` (`5f328cce749b2760cb61dcac30db29432685af69`); central-side `status.c` integration is deferred to a separate slice.

## Verification

```bash
python3 -m json.tool boards/shields/sharp_mip/presets.json > /dev/null
node scripts/check-product-records.mjs
```
