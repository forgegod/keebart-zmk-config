# Display Combinations and Fork License Audit

Audit record and baseline guide for `boards/shields/sharp_mip/` display presets, animations, and custom central widgets targeting Keebart split keyboards.

## Current Baseline

The checked-out shield at `boards/shields/sharp_mip/` drives a 160x68 Sharp Memory-in-Pixel (`sharp,ls0xx`) panel in portrait orientation on ZMK `v0.3` with LVGL 8 (`LV_COLOR_DEPTH_1`, 1-bit indexed bitmaps via `LV_IMG_CF_INDEXED_1BIT`):

- **Existing artwork:** `balloon` and `mountain` in `boards/shields/sharp_mip/widgets/art.c`, each `140x68` pixels (`data_size = 1232` bytes per image, `2464` bytes combined).
- **Current selection behavior:** `boards/shields/sharp_mip/widgets/peripheral_status.c` supports Kconfig-selected presets (`RANDOM_BOOT` default using `art_pool[sys_rand32_get() % 2U]`, `MOUNTAIN`, `BALLOON`, and `URCHIN_LOOP` via `lv_animimg`).
- **Wired Kconfig options:** `CONFIG_SHARP_MIP_WIDGET_STATUS`, `CONFIG_SHARP_MIP_WIDGET_INVERTED`, `CONFIG_SHARP_MIP_ROTATE_180`, `CONFIG_SHARP_MIP_DISPLAY_PRESET_{RANDOM_BOOT,MOUNTAIN,BALLOON,URCHIN_LOOP}`, and `CONFIG_SHARP_MIP_ART_DURATION_MS` (available with `URCHIN_LOOP` or `SHARP_MIP_RUNTIME_ART_ANIM`, range `300..600000`, default `9600` ms) in `boards/shields/sharp_mip/Kconfig.defconfig`.
- **Central animation** — Enable the drumming cat on Keebart Mod with `CONFIG_SHARP_MIP_CENTRAL_BONGO_CAT=y`. See [WPM-Reactive Drumming Cat](#wpm-reactive-drumming-cat).
- **Unimplemented preset** — `slideshow_hammerbeam` remains external because the artwork consent is personal to GPeye. See the [central audit](#central-status-screen--add-ons-audit) for `centralStyles` and `centralAddons`.
- **Machine-readable manifest:** [presets.json](../boards/shields/sharp_mip/presets.json) (`schemaVersion: 1`).

## Forgegod Fork License Audit (15 Forks)

All HEAD commit SHAs, default branches, and root license files below were inspected read-only via `gh api` on 2026-12-21.

| Fork | Default branch | HEAD commit SHA | Root LICENSE | Copyright notice (root LICENSE) | Reuse policy and audit notes |
| --- | --- | --- | --- | --- | --- |
| `forgegod/GPeye-urchin-peripheral-animation` | `main` | `8b79464acfa8bb4c668e53049ad28b57889f2fe1` | MIT | `Copyright (c) 2024 GPeye` | Code and frames MIT-licensed (root `LICENSE`). **Cleared & integrated** as `anim_urchin_loop` (`corro01`–`corro12`); full MIT text in `THIRD_PARTY_NOTICES.md`. |
| `forgegod/GPeye-hammerbeam-slideshow` | `main` | `9c16436efa4c87d19e2e4558927969c7ddd5851d` | MIT | `Copyright (c) 2024 GPeye` | Code MIT-licensed. **Not copied** (`cleared: false`, `implemented: false`): upstream README states Hammerbeam granted consent to GPeye personally rather than a general redistribution license; flash budget ~36,960 B. |
| `forgegod/M165437-nice-view-gem` | `main` | `0a50fe209d929c916c5664c6affd0f4977c6b012` | MIT | `Copyright (c) 2024 Michael Schmidt-Voigt` | Code MIT-licensed. Retain copyright/license notice if adapting code; audit bundled imagery separately. |
| `forgegod/YousefHadder-corne-zmk` | `master` | `68260d09a3b4bc00299302fc0ca411d1c6193e90` | **None** (404) | — | **Reference only — do NOT copy verbatim.** No root `LICENSE` file present (root contains `.github`, `.gitignore`, `README.md`, `assets`, `boards`, `build.yaml`, `config`, `keymap.md`, `scripts`, `tests`, `zephyr`). |
| `forgegod/dsifry-nice-view-mod` | `main` | `5f328cce749b2760cb61dcac30db29432685af69` | MIT | `Copyright (c) 2024 GPeye` | Code MIT-licensed. The [external sprites](../LICENSES/BONGO_CAT_NOTICE.md) remain excluded from vendoring. |
| `forgegod/mctechnology17-zmk-nice-oled` | `main` | `84a98807fd97f8930859d1eb633966aaec17b72a` | MIT | `Copyright (c) 2024 Marcos Chow Castro` | Code MIT-licensed except Raw HID firmware (**uncleared, do not copy**) and bundled fonts. Retain the copyright and license notice if adapting cleared code. Audit OLED artwork and sprites separately before copying. See the [central audit](#central-status-screen--add-ons-audit). |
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

- **Cleared artwork** — Balloon, Mountain, the 12 Urchin frames and the four original drumming cat frames are MIT-licensed. See the [Sharp MIP inventory](../THIRD_PARTY_NOTICES.md#sharp-mip-source-and-artwork-inventory) for sources and copyright notices.
- **MIT forks with artwork pending audit (`cleared: false`):** Code reuse requires preserving upstream MIT license headers, while bitmap frames, sprites, and fonts require an explicit provenance check before copying into this repository.
- **No root LICENSE (`YousefHadder-corne-zmk`, `whoop-t-nice-shield-collection`, `zzeneg-zmk-nice-view-hid`):** Treat strictly as reference/index material; do not copy code or assets verbatim.
- **Third-party IP (`GPeye-mario-peripheral-animation`, `Ziembski-nice-view-press-start`):** Never ship copyrighted game sprites. Use only the animation/timer code pattern from `GPeye-mario-peripheral-animation`, and clear sprite and font licenses separately for `Ziembski-nice-view-press-start`.

## Central Status Screen & Add-Ons Audit

The table records the six pinned source checkouts and scopes clearance to the code, fonts, and artwork identified here. The earlier fork inventory records its own audit date and revisions. See [Third-Party Notices](../THIRD_PARTY_NOTICES.md#central-status-screen-and-add-on-reference-audit) for verbatim licenses and file-level evidence.

| Fork and audited commit | Code | Fonts | Artwork and clearance |
| --- | --- | --- | --- |
| `forgegod/am-nice-view-strata` at `e7f18e2097600fa5d8226dd572cb869d703bf487` | MIT, 2026 am. Targets ZMK v0.3 and uses LVGL 8 canvas APIs. | None. The central widget plots pixels directly. | **Cleared** for the nine icons in `src/strata/assets/icons.txt`, compiled into `src/strata/assets.c`. The USB icon is Pixelarticons (MIT, 2019 Gerrit Halfmann). The source credits the remaining icons as drawn for Strata. |
| `forgegod/M165437-nice-view-gem` at `7794ebf7f75d7e16cb05240bcffe6c5a45ef5b44` | MIT, 2024 Michael Schmidt-Voigt. LVGL 8 canvas and indexed image APIs. | CC0 1.0, Jayvee Enaguas (2009–2018), explicitly stated in the generated `assets/pixel_operator_mono.c` header. The clone has no separate font license file. | **Uncleared.** The README credits TX-6 inspiration and possible pixel reuse. It credits Trixelized for lending the crystal in `assets/crystal.c`. The clone supplies no clear redistribution grant for the status bitmaps in `assets/images.c` or the crystal. |
| `forgegod/infely-nice-view-battery` at `a9ebccd6309e21525577dc35fea4eb107bda7cd1` | MIT, 2024 Oleksandr Vasyliev. LVGL 8 canvas, indexed images, and a procedurally drawn fill and text outline. | CC0 1.0, Jayvee Enaguas (2009–2018), stated in the header of `assets/font.c` for the Pixel Operator Mono Bold conversion. | **Uncleared.** Battery outline and mask, charge bolt, output, layer, link, and profile bitmaps have no asset provenance in their headers or the README. |
| `forgegod/kevinpastor-nice-view-elemental` at `69c2ecd56b0b870ddb94b79110ef5a2152ca4a3a` | MIT, 2024 Kevin Pastor. The README describes LVGL 8.3 and the code uses its canvas and timer APIs. | **Uncleared** for all four custom glyph tables. PixelForge and LVGL conversion credits and the Photopea sizing comments do not establish the underlying font license. | **Uncleared.** Seven noise backgrounds, Bluetooth and USB images, and README visuals lack per-asset provenance and licensing. Battery shapes drawn by the renderer are code. |
| `forgegod/mctechnology17-zmk-nice-oled` at `84a98807fd97f8930859d1eb633966aaec17b72a` | Root MIT, 2024 Marcos Chow Castro. Modifier and lock widget sources and headers separately identify the 2024 ZMK Contributors and MIT. **Raw HID firmware is uncleared** for the provenance reasons below. | The 16px Pixel Operator conversion says CC0 1.0, while the bundled TTF declares SIL OFL 1.1. The other generated sizes lack license statements and the Jurassic Park TTF lacks a verified grant. Exclude fork fonts from add-ons. | Exclude Luna, Bongo Cat, unverified rotated modifier bitmaps, and the fork's other unverified artwork. The cleared modifier and lock add-on scope uses event logic and baseline LVGL text. |
| `forgegod/zzeneg-qmk-hid-host` at `fceaea1c81887fcb869662c7a62b065083166273` | MIT, 2023 Evgenii Vilkov. Cleared as a standalone host companion and protocol reference. | No bundled fonts. | No bundled artwork. |

- **Strata options.** Upstream `CONFIG_NICE_VIEW_STRATA_BASE_LAYER_SECOND=y` puts the base layer second from the bottom. Setting it to `n` follows keymap order. The upstream `ANIMATION=y` and `ANIMATION_FRAME_MS=80` (range 30–1000) apply to the peripheral swell, so central metadata exposes only the layer order.
- **Gem and Elemental options.** Gem's central WPM chart defaults to a fixed range with maximum 100. Its crystal animation is peripheral-only. Elemental defaults to a background and animation at 250 ms per frame, with shadow and outline enabled. Its renderer always uppercases the layer name despite the declared `CAPITALIZATION` option. LVGL compatibility is based on source inspection.
- **OLED add-ons.** `widgets/modifiers.c` reads explicit modifiers on `zmk_keycode_state_changed`. `widgets/hid_indicators.c` reads Caps, Num, and Scroll Lock bits on `zmk_hid_indicators_changed`. The pinned lock widget leaves its label blank when its sprite options are disabled. The planned text indicators need their own renderer.
- **Raw HID provenance.** nice-oled builds its local Raw HID events, dispatcher, USB transport, and optional BLE HOG transport. Those four C files and their three headers lack copyright and SPDX headers. The root README and `ZMK_RAW_HID/README-ZMK_RAW_HID.md` explicitly credit ports from `zzeneg/zmk-raw-hid` and `zzeneg/zmk-nice-view-hid`. The root README also credits `badjeff/zmk-hid-io` generally. The inspected Raw HID files contain no direct attribution to those projects and establish no independent reuse grant. The MIT companion does not clear the firmware.
- **Reference-only exclusions.** `zzeneg/zmk-raw-hid`, `badjeff/zmk-hid-io`, `forgegod/zzeneg-zmk-nice-view-hid`, and `haerttrich/zmk-nice-custom` lack a root `LICENSE` and supply no code or assets for this change. Compact uses `Keebart/display-presets` only for visual and UX inspiration. The [paired preset catalog](#keebart-paired-presets) relies on individual community licenses.

### Verified Raw HID Host Protocol

`src/keyboard.rs` defaults to usage page `0xFF60` and usage `0x61`. Reports carry 32 bytes including the opcode. The host pads or truncates to 32 bytes and prepends report ID `0x00` for the 33-byte HIDAPI write buffer. Reads use a 32-byte buffer. The opcode map comes from `src/data_type.rs` and the corresponding providers at the pinned revision.

| Opcode | Host data |
| --- | --- |
| `0xAA` | Time (hour and minute) |
| `0xAB` | System volume |
| `0xAC` | Input layout index |
| `0xAD` | Media artist on Linux and Windows |
| `0xAE` | Media title on Linux and Windows. macOS uses the same opcode for its eight-byte Spotify text. |
| `0xAF` | Weather (signed Celsius byte on Linux and macOS) |
| `0xB0` | Linux compact media text (eight bytes, space-padded) |
| `0xB1` | Linux extended media metadata (opt-in) |

The relay protocol uses `0xCC` from the device and `0xCD` to the device. Host opcode coverage describes the pinned companion. The nice-oled dispatcher implements time, volume, layout, weather, and conditional macOS Spotify. Its separate media widget references `0xB0`.

### Central Manifest Metadata

`centralStyles` describes Keebart Mod, Strata, Compact, WPM Gauge, Battery Minimal, and Bold Type, along with planning entries for Gem, Battery, and Elemental. Keebart Mod uses the existing internal ID `default` and `CONFIG_SHARP_MIP_CENTRAL_STYLE_DEFAULT`. The catalog lists compatible opt-in add-ons per style. The 68×160 SVG paths are relative to the editor asset root and identify previews generated by the editor.

## Preset Manifest and Display Slot Coordinates

`boards/shields/sharp_mip/presets.json` declares:

- **Hardware capability:** `sharp_mip`, `160x68`, portrait, split-capable, rotation `[0, 180]`, ZMK `v0.3`, LVGL `8`.
- **Keyboard `x_displays` slot coordinates:**
  - `corne_choc_pro` (`default_layout`): central `(x=6.12, y=0.78, w=0.74, h=1.76)`, peripheral `(x=8.12, y=0.78, w=0.74, h=1.76)`, `replaces_positions: [6, 7, 20, 21]`, `rotation_deg: 0`.
  - `corne_choc_pro` (`five_col_layout`): shifted `-1.0` on `x` — central `(x=5.12, y=0.78, w=0.74, h=1.76)`, peripheral `(x=7.12, y=0.78, w=0.74, h=1.76)`, `replaces_positions: [5, 6, 17, 18]`, `rotation_deg: 0`.
  - `sofle_choc_pro` (`default_layout`): central `(x=6.12, y=0.78, w=0.74, h=1.76)`, peripheral `(x=8.12, y=0.78, w=0.74, h=1.76)`, `replaces_positions: []`, `rotation_deg: 180`.
  - `piantor_pro_bt`: `verified: false` (pending live photo verification).
- **Presets** — Five presets are cleared (`random_boot_balloon_mountain`, `static_mountain`, `static_balloon`, `anim_urchin_loop`, `central_bongo_cat`). Only `slideshow_hammerbeam` remains uncleared. All presets require LVGL 8, support `CONFIG_SHARP_MIP_WIDGET_INVERTED`, and require reflashing.

## Keebart paired presets

The ten [paired designs](../boards/shields/sharp_mip/presets.json) each supply a
full-screen left and right view. Use the regular Sharp MiP board targets. Set
the same two options on **both halves**, for example in the board's `.conf` file.

```ini
CONFIG_SHARP_MIP_KEEBART_PRESET=y
CONFIG_SHARP_MIP_KEEBART_PRESET_FAMYLIAR=y
```

The first flag defaults to `n`. The second selects one design from the table.
Horizon is the default when only the first flag is set. Changing designs
requires rebuilding and reflashing both halves. Paired mode takes over the
screen. Leave style, artwork and runtime switches off. The
[RGB overlay](#rgb-control-overlay) is the only supported add-on in paired
mode. Use regular targets and leave the dedicated `_art` targets for runtime
artwork switching. Turning off paired mode restores the existing
display options and keeps the saved artwork indices intact.

| Choice suffix after `CONFIG_SHARP_MIP_KEEBART_PRESET_` | Animation |
| --- | --- |
| `KEEBART_HORIZON` | events |
| `FAMYLIAR`, `FOREST_FRIENDS`, `FROG_POND` | balanced |
| `KEEBART_WORLDWAVE`, `KEEBART_WORLDWAVE_CRAB` | always |
| `ROLLING`, `UNIX`, `VIM`, `Z16068` | balanced |

Keep `studio-rpc-usb-uart` and `CONFIG_ZMK_STUDIO=y` on the left for USB Studio.
[build.yaml](../build.yaml) includes matching Corne Choc Pro pairs for Horizon,
Famyliar and Worldwave. Both views honor `CONFIG_SHARP_MIP_WIDGET_INVERTED` and
`CONFIG_SHARP_MIP_ROTATE_180`. The shield enforces a 4,096-byte minimum
dedicated display stack. ZMK v0.3 declares its 2,048-byte thread default before
the shield. The build applies the larger minimum when compiling display
`main.c`. Check the size of `display_work_stack_area` in the ELF or link map.

### RGB control overlay

On RGB boards such as Sofle Choc Pro DE, add these lines to the shared
`.conf` for either a paired design or Mix & Match. Both halves must have
underglow and the custom Sharp MiP status screen enabled.

```ini
CONFIG_SHARP_MIP_CENTRAL_RGB_CONTROL_OVERLAY=y
CONFIG_SHARP_MIP_CENTRAL_RGB_CONTROL_OVERLAY_TIMEOUT_MS=1500
```

Only the central or standalone display shows RGB feedback. The overlay is
off by default. Its timeout defaults to 2,000 ms and accepts 500–10,000 ms.
Direct `&rgb_ug` bindings for `RGB_EFF`, `RGB_EFR`, `RGB_HUI`, `RGB_HUD`,
`RGB_SAI`, `RGB_SAD`, `RGB_BRI` and `RGB_BRD` restart the timer. The toggle
binding leaves the timer alone. Keep saturation and brightness steps at
50 or below.

The Sofle Choc Pro DE Frog Pond pair in [build.yaml](../build.yaml) uses
the same RGB settings on each half. The central LVGL pool defaults to
8,192 bytes with the overlay. The paired peripheral keeps 4,096 bytes.
The [post-build check](../scripts/check_rgb_overlay.py) reads `zephyr/zmk.map`
and reports free FLASH and RAM in the build log. It requires the central
overlay position listener to precede the keymap listener and rejects any
peripheral build that links the overlay.

Local Frog Pond measurements with ZMK v0.3, Zephyr `dacab4875df7` and
Zephyr SDK 0.16.9 used a 1,500 ms timeout and Studio on the left. Both
halves linked a 4,096-byte display stack. The right UF2 was byte-identical
with the overlay setting on and off.

| Sofle Choc Pro DE | Free FLASH (bytes) | Free RAM (bytes) |
| --- | ---: | ---: |
| Left | 442,032 | 162,746 |
| Right | 549,144 | 213,684 |

On hardware, check the text orientation and contrast against the preset.
Press an adjustment twice, then leave the keyboard untouched. The latest
frame should reappear after the last timeout, even on Horizon with no new
events. The right display should keep showing its own view throughout.

### Four-slot spatial RGB

Enable the Keebart effect renderer by adding these settings to the shared
board `.conf`. This example overrides slot 0 with the vertical gradient.

```ini
CONFIG_ZMK_RGB_UNDERGLOW=y
CONFIG_KEEBART_SPATIAL_RGB=y
CONFIG_KEEBART_RGB_SLOT_0=4
CONFIG_KEEBART_RGB_SLOT_1=6
CONFIG_KEEBART_RGB_SLOT_2=13
CONFIG_KEEBART_RGB_SLOT_3=14
```

The feature defaults to off. When enabled without overrides, the four slots
use Solid (2), Breathing (6), Cycle All (13), and Cycle X (14). Each selector
accepts an effect ID from 0 to 44. IDs 0 and 1 render black. The Accent effect
uses the renderer's positional accent. The
[Sharp MiP preset catalog](../boards/shields/sharp_mip/presets.json) publishes
the IDs, overlay labels, reactive flags, and Kconfig names under
`capability.keebart_spatial_rgb`.

Use the same selectors on both halves. `&rgb_ug RGB_EFF` and `RGB_EFR` cycle
through the four slots using ZMK's existing split behavior. The optional
Sharp MiP overlay displays the effect label and slot number from `1/4` through
`4/4`. Its stock labels apply when spatial RGB is disabled.

`CONFIG_ZMK_RGB_UNDERGLOW_EFF_START` sets the starting **slot index** (0–3).
Saved color, speed, slot, and on preference in ZMK's `rgb/underglow/state`
settings record take precedence over the start defaults. Brightness controls
use the usual 0–100 scale and map to the configured minimum and maximum
before rendering. Effects can dim below that range as part of the animation.
Speed settings 1–5 span the renderer's 0–255 speed range. The idle and USB
auto-off options temporarily blank the strip and restore output when all
configured conditions allow it. The toggle and overlay reflect the saved on
preference during temporary blanking.

Corne, Piantor, and Sofle use full split coordinates. Five-column Corne and
Piantor builds skip the three outer-column positions in each LED chain.
Time-based effects use the same spatial coordinate system on both halves and
advance on each half's local clock. Reactive effects (29 and 31–42) use
physical presses from the originating half, including on the peripheral.

The `sofle_choc_pro_de_left_spatial_rgb` and
`sofle_choc_pro_de_right_spatial_rgb` smoke targets select effects 4 and 14
for slots 0 and 3. The left target enables ZMK Studio, includes USB Studio
RPC, and links the RGB overlay. Run `python3 scripts/test_spatial_rgb.py` for
the host renderer and catalog checks.

Local smoke builds with ZMK v0.3, Zephyr `dacab4875df7` and Zephyr SDK 0.16.9
reported the following linker headroom. Spatial RGB allocates at least
1,024 bytes to the low-priority worker stack so there is room for the SPI
driver and floating-point interrupt frame.

| Sofle Choc Pro DE spatial RGB | Free FLASH (bytes) | Free RAM (bytes) |
| --- | ---: | ---: |
| Left | 420,636 | 147,978 |
| Right | 528,044 | 208,132 |

### Battery and split status

- **Events** redraws on changes without a preset timer. **Balanced** requests
  frames every 100 ms for ten seconds after input, then every 500 ms until
  sixty seconds, then waits for events. **Always** requests 100 ms frames
  throughout active use. Idle and sleep pause all three modes. The display
  queue updates changed rows only. Prefer Horizon for fewer redraws.
- Paired split builds require `CONFIG_ZMK_SPLIT_BLE=y`. With the pinned
  module, `CONFIG_SHARP_MIP_KEEBART_SYNC` defaults to `y`.
  [Status sync](#opt-in-peripheral-status-sync-ussync)
  carries central battery and USB power, WPM, modifiers, locks, active profile
  and layer index. An encrypted BLE characteristic on the right supplies
  its battery and USB power to the left and accepts transport, bonded and connected
  masks for five profiles, and Caps Word from the left. The left retries a
  failed read or subscription up to five times per connection and cancels
  pending retries on disconnect. Sync adds split traffic. Set the option
  to `n` on both halves for local status only.
- The left uses printable Studio layer names with an `L<n>` fallback. The
  right uses local `CONFIG_ZMK_LAYER_PERIPHERAL_LABEL_<n>` labels or `L<n>`.
  The right provides `OFFLINE` when disconnected and `SYNCING` while waiting
  for a layer event on the current connection or when sync is disabled.
  The pinned module suppresses unchanged layer events, so the first layer
  change may be needed to leave `SYNCING`. Which fields appear depends on
  the design. Charging icons indicate USB power.
- Only the latest key label is available on the left. The display bridge
  sends no key labels and keeps no keystroke history. Each half counts and
  locates its own physical presses. Remote presses still wake animations
  on the left. Right-side reactions use local presses and synced WPM. The WPM
  chart stores ten speed samples.
- Before relying on a pair, check panel orientation and contrast, split
  reconnect, charging icons, layer and profile changes, idle and wake, and
  Studio access over USB on hardware. Battery life and panel behavior have
  not been measured on a physical pair.

### Flash measurements

`flashDeltaBytes` gives the signed change for each half from the linker's
FLASH usage on Corne Choc Pro. Baselines are 380,360 bytes for the Studio
left and 274,864 bytes for the right. Negative numbers indicate savings.
Measurements use ZMK v0.3, Zephyr `dacab4875df7`, Zephyr SDK 0.16.8, the
`sharp_mip` shield and paired sync enabled for all ten pairs. Compare linked
firmware sizes with the same toolchain and flags. UF2 file size includes
packaging overhead.

### Sources

- [config/west.yml](../config/west.yml) pins [zmkee/keebart-display-presets](https://github.com/zmkee/keebart-display-presets/tree/699909b08b70ac8bfe2d445a198482fd2893961f)
  at `699909b08b70ac8bfe2d445a198482fd2893961f`. Run `west update keebart-display-presets`
  in the West workspace to fetch the data checkout. Each community `entry` is relative
  to `keebart-display-presets/presets/community/<id>/`. The project has no Zephyr module.
  CMake uses `ZEPHYR_KEEBART_DISPLAY_PRESETS_MODULE_DIR` when supplied and
  otherwise looks under `${WEST_TOPDIR}/keebart-display-presets`.
- [keebart_presets/](../boards/shields/sharp_mip/keebart_presets/) contains only the
  MIT ABI header `mip_preset.h`, drawing helpers `mip_canvas.h` and Sharp MiP
  `presets/keebart_horizon/preset.c` from [Keebart/zmk-config](https://github.com/Keebart/zmk-config/tree/cd98db39164f61fb94646432bb9293331dce58db/boards/shields/sharp_mip/display)
  (`keebart-studio` at `cd98db39164f61fb94646432bb9293331dce58db`). Resolve Horizon's
  Sharp MiP entry from this local directory. The contest repository has no root
  license. Exclude its tools, SDK, animation helpers and official sources from imports.

### Reading the catalog

| Fields | Meaning |
| --- | --- |
| `id`, `name`, `tagline`, `description`, `author` | Stable ID, display copy and author (`name`, `github`). |
| `sourceFork`, `pinnedRef` | Repository and full commit for the Sharp MiP source. |
| `animationMode` | First-line Sharp MiP directive (`events`, `balanced` or `always`). Horizon has no directive and defaults to `events`. |
| `kconfigEnableSymbol`, `kconfigSymbol`, `implemented` | Build gate `CONFIG_SHARP_MIP_KEEBART_PRESET` and choice `CONFIG_SHARP_MIP_KEEBART_PRESET_<UPPER_ID>`. Offer a selection only when implemented. |
| `boards`, `displays` | Top-level boards mirror Sharp MiP. Each display records upstream `supported`, relative `entry` and `boards`. An absent variant uses `false`, `null` and `[]`. |
| `license` | `code`, `artwork`, `cleared`, `attributions` and `noticePath`. Clearance applies to use within the listed Sharp MiP preset under the [recorded terms](../THIRD_PARTY_NOTICES.md#keebart-paired-presets). Preserve Worldwave's reserved works, photo credits and z16068 icon licenses. |

Keep both `sharp_mip_68x160` and `oled_64x128` keys even for future OLED-only entries.
Horizon, Famyliar, Rolling, Unix and Vim have OLED counterparts. Horizon's OLED
record identifies the separate contest pin and uses an entry relative to
`presets/official/keebart_horizon/`. OLED availability is metadata only for future
wired/QMK work. It grants no source clearance and enables no build target.

When updating the community pin, compare each folder's `preset.json`, animation
directive and license files with the catalog. The separately maintained clean-room
audit tool `scripts/sync_keebart_presets.py` accepts `--presets-repo` for the
checkout and `--manifest` for this catalog in `--check` mode. Review artwork
permissions and update the notices alongside the pin.

## Artwork clearance status

- **`anim_urchin_loop` (`corro01`–`corro12`):** **Cleared & integrated** in `boards/shields/sharp_mip/widgets/art_urchin.c` (compiled on the peripheral for the loop preset or runtime animation). Source file header in `forgegod/GPeye-urchin-peripheral-animation` (`8b79464acfa8bb4c668e53049ad28b57889f2fe1`) carries `SPDX-License-Identifier: MIT` (`Copyright (c) 2023 Collin Hodge`, `Copyright (c) 2023 The ZMK Contributors`), and the repo root `LICENSE` grants MIT under `Copyright (c) 2024 GPeye` (full MIT text preserved in `THIRD_PARTY_NOTICES.md`). 12 × 1232 B = 14,784 B. Default total animation duration: `9600` ms (`CONFIG_SHARP_MIP_ART_DURATION_MS`).
- **`slideshow_hammerbeam` (30 slides):** **Pinned as opt-in external west module** (`hammerbeam-slideshow` in `config/west.yml`, `forgegod/GPeye-hammerbeam-slideshow` @ `9c16436efa4c87d19e2e4558927969c7ddd5851d`, **0 bytes vendored**). Upstream README states Hammerbeam granted consent to GPeye personally rather than a general open redistribution license (`cleared: false`, `implemented: false` for `sharp_mip`); opt-in builds select external shield `nice_view_custom` (`flashWarning: true`, ~36,960 B payload). Default `build.yaml` targets stay untouched.
- **`central_bongo_cat`** — Uses [original MIT artwork](../boards/shields/sharp_mip/widgets/bongo_cat_art.c) by keebart-zmk-config Contributors (since 2026-12-27). The [historical notice](../LICENSES/BONGO_CAT_NOTICE.md) covers the external artwork credited to @StrayRogue and @DitzyFlama. Zero bytes from `dsifry/nice-view-mod`'s `bongocatart.c` are vendored.

## WPM-reactive drumming cat

Set `CONFIG_SHARP_MIP_CENTRAL_BONGO_CAT=y` on a central build (default `n`). It requires `ZMK_DISPLAY`, `SHARP_MIP_WIDGET_STATUS`, `ZMK_WPM`, and Keebart Mod as Start or an included runtime style. The kitten occupies the space between the battery and connection icons above and a compact ten-sample WPM chart and numeric readout below. Profiles, add-on rows and the layer label keep their positions.

| WPM | Pose and timing |
| --- | --- |
| 0 | Resting, animation timer stopped |
| 1–59 | Alternate left and right taps every 300 ms |
| 60+ | Insert a two-paw strike between taps, changing frames every 150 ms |

Each 68×40 LVGL 8 indexed frame uses an 8-byte palette and 40 rows of 9 bytes. The manifest counts 4 × 368 = 1,472 bytes of artwork, excluding image descriptors and code.

**Hardware check** — Verify the three speed ranges, including steady typing, then stop and wait for zero WPM. Check the number and chart, charging icon and layer label. With runtime switching enabled, cycle away while typing and back to Keebart Mod. Verify the animation resumes at the current speed.

## Runtime Artwork Switcher

Bind `&sharp_mip_art_next` without arguments. The central broadcasts each press via ZMK's `BEHAVIOR_LOCALITY_GLOBAL` split channel. The peripheral changes artwork on `zmk_display_work_q()`.

| Kconfig option | Default | Effect |
| --- | --- | --- |
| `CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH` | `n` | Enables cycling and requires `ZMK_DISPLAY` and `SHARP_MIP_WIDGET_STATUS`. |
| `CONFIG_SHARP_MIP_RUNTIME_ART_INCLUDE_BALLOON` | `y` | Includes Balloon (0) when cycling. |
| `CONFIG_SHARP_MIP_RUNTIME_ART_INCLUDE_MOUNTAIN` | `y` | Includes Mountain (1) when cycling. |
| `CONFIG_SHARP_MIP_RUNTIME_ART_ANIM` | `n`, or `y` with Urchin Start | Includes Urchin Loop (2) when cycling. The 12 frames repeat indefinitely with `CONFIG_SHARP_MIP_ART_DURATION_MS` per loop (default 9600 ms). |
| `CONFIG_SHARP_MIP_RUNTIME_ART_ORDER` | `""` | Built-in order is `balloon,mountain,urchin_loop`, skipping excluded artwork. |
| `CONFIG_SHARP_MIP_RUNTIME_ART_PERSIST` | `n` | Requires the switcher and `SETTINGS`. Saves to `sharp_mip/art/idx`. |

The configured Start artwork is always included. Random Start keeps both Balloon and Mountain eligible and rolls between them when there is no eligible saved selection. For Urchin Loop Start and a two-artwork cycle, set these options on the peripheral.

```conf
CONFIG_SHARP_MIP_DISPLAY_PRESET_URCHIN_LOOP=y
CONFIG_SHARP_MIP_RUNTIME_ART_SWITCH=y
CONFIG_SHARP_MIP_RUNTIME_ART_INCLUDE_BALLOON=n
CONFIG_SHARP_MIP_RUNTIME_ART_ORDER="urchin_loop,mountain"
```

Urchin Loop starts automatically unless an eligible saved selection takes priority. Each press alternates between it and Mountain. With the runtime switch off, the Urchin Loop preset displays fixed animation.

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

The table records measurements from `0d2cc59`. The full-cycle `sofle_choc_pro_de_art_right.uf2` uses `SWITCH=y, PERSIST=y, ANIM=y`. The operator verified on `1c57b85` that `RAISE + G` cycles through Balloon, Mountain, and the 12-frame Urchin Loop.

## Runtime Central Style Switcher

Bind `&sharp_mip_central_style_next` without arguments. The behavior uses `BEHAVIOR_LOCALITY_CENTRAL`, so it executes locally on the central half without split BLE traffic. Each press runs on `zmk_display_work_q()`, unmounts the active style (running `LV_EVENT_DELETE` to remove event-list nodes and delete timers), clears `status_widget.state`, and mounts the next cleared central style inside a fixed `160x68` container. All six styles reuse the three static canvas buffers inside `struct zmk_widget_status`, keeping `sharp_mip_rgb_control_overlay` intact above the container.

| Kconfig option | Default | Effect |
| --- | --- | --- |
| `CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH` | `n` | Enables `&sharp_mip_central_style_next` and defaults `LV_Z_MEM_POOL_SIZE` to `8192`. |
| `CONFIG_SHARP_MIP_CENTRAL_RUNTIME_ORDER` | `""` | Uses the built-in order in the table below. |
| `CONFIG_SHARP_MIP_CENTRAL_RUNTIME_PERSIST` | `n` | Requires the switcher and `SETTINGS`. Saves to `sharp_mip/style/idx`. |

| Stable ID | Order token | Inclusion flag (defaults to `y` with runtime switching) |
| --- | --- | --- |
| 0 | `default` | `CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_DEFAULT` (Keebart Mod with optional Bongo Cat) |
| 1 | `strata` | `CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_STRATA` |
| 2 | `compact` | `CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_COMPACT` |
| 3 | `wpm_gauge` | `CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_WPM_GAUGE` |
| 4 | `battery_minimal` | `CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_BATTERY_MINIMAL` |
| 5 | `bold_type` | `CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_BOLD_TYPE` |

Set an inclusion flag to `n` to omit that style and its dedicated assets, including the Pixel Operator font for WPM Gauge or Battery Minimal. The `CONFIG_SHARP_MIP_CENTRAL_STYLE_*` choice always includes its Start style. Keebart Mod and Compact select WPM and their text fonts, WPM Gauge selects WPM, and Bold Type selects Montserrat 14 and UNSCII 8 alongside the common Montserrat 16 font. Enabled add-ons select their own fonts.

```conf
CONFIG_SHARP_MIP_CENTRAL_RUNTIME_SWITCH=y
CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_STRATA=n
CONFIG_SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_WPM_GAUGE=n
CONFIG_SHARP_MIP_CENTRAL_RUNTIME_ORDER="compact,default,bold_type,battery_minimal"
```

- **Devicetree binding:** `boards/shields/sharp_mip/dts/bindings/behaviors/zmk,behavior-sharp-mip-central-style-next.yaml` (`compatible = "zmk,behavior-sharp-mip-central-style-next"`, `#binding-cells = <0>`).
- **Opt-in DTSI node:** Include `<behaviors/sharp_mip_central_style_next.dtsi>` in a keymap to define `sharp_mip_central_style_next: csty_nxt` (8-character node name, matching ZMK v0.3's `ZMK_SPLIT_RUN_BEHAVIOR_DEV_LEN` limit).
- **Hardware verification:** **Passed** on physical Sofle Choc Pro BT DE (`5094a73`, CI run `51543384314`). Operator flashed both `sofle_choc_pro_de_art_left.uf2` and `sofle_choc_pro_de_art_right.uf2` and confirmed `RAISE + F` (6 central styles) and `RAISE + G` (3 peripheral art themes) work as expected.

### Press Order and Saved Selections

The order string defines the press sequence and wraps to the first token. Start determines the initial screen when there is no eligible saved selection. Spaces and other ASCII whitespace around tokens are trimmed. The firmware keeps the first occurrence of each included token, logs unknown or excluded tokens, and appends any omitted included entries in built-in order. Presses have no effect when only one screen is available.

Each half saves its setting one second after the last successful switch. The two bytes contain the stable screen ID and the configured Start preset. A restore requires the saved screen to be included and the configured Start to match. Random Start uses preset ID 255 consistently across boots. Legacy one-byte records restore when their ID is included and upgrade after the next switch that saves. Boot and restore do not write flash.

Editors can check `capability.runtimeCycleSubsets` and `capability.runtimeCycleOrder` in `presets.json`. The top-level `kconfig` object names the switch, persistence, and order symbols, while each selectable entry exposes `runtimeIncludeSymbol`, `runtimeToken`, and `runtimeCycleId`. Sort by `runtimeCycleId` for built-in order. On catalogs without the capability flags, use legacy fixed-order behavior and omit subset and order settings.

## Opt-in Peripheral Status Sync (`ussync`)

`config/west.yml` pins `zmk-peripheral-status-sync` (`forgegod/mctechnology17-zmk-peripheral-status-sync` @ `fc84b4a4b806cb0b7ddb7b9d01f69e82708aece1`, 26/26 `.c`/`.h` files `SPDX-License-Identifier: MIT`, recorded in `THIRD_PARTY_NOTICES.md`). Outside paired mode, the module options (`ZMK_PERIPHERAL_STATUS_SYNC_WPM`, `_MODIFIERS`, `_PROFILE`, `_LAYER`, `_CENTRAL_BATTERY`, `_HID_INDICATORS`, and peripheral state flags) default to `n`. The runtime artwork behavior uses the existing global split channel.

## Raw HID Host Telemetry & ZMK Studio USB Coexistence

- **Hardware verification:** **Passed (operator-approved coexistence)** on physical Sofle Choc Pro BT DE (`5af630c`, CI run `52494784723`, `36/36` jobs green). Operator confirmed Bluetooth connectivity, flashed `sofle_choc_pro_de_left_raw_hid.uf2` with both `studio-rpc-usb-uart` (`CONFIG_ZMK_STUDIO=y`) and `CONFIG_SHARP_MIP_CENTRAL_RAW_HID=y`, ran `forgegod/zzeneg-qmk-hid-host` on Windows (`PID 0x615e`), verified the upright `68×22` slot displays live time, volume, and Windows keyboard layout without overlap while the browser's ZMK Studio WebSerial USB interface unlocks and reads the live keymap simultaneously, and explicitly authorized relaxing the `AGENTS.md` guardrail ahead of Windows weather provider support.
- **Policy update:** `AGENTS.md` and `boards/shields/sharp_mip/presets.json` now approve opt-in Raw HID targets coexisting with `studio-rpc-usb-uart` + `CONFIG_ZMK_STUDIO=y` (`CONFIG_SHARP_MIP_CENTRAL_RAW_HID` remains `default n`). `sofle_choc_pro_de_left_raw_hid` also enables `CONFIG_SHARP_MIP_CENTRAL_RAW_HID_WEATHER=y` (renders alongside volume once a host sends `0xAF`; live weather display remains pending host Windows weather support).

## Verification

```bash
python3 -m json.tool boards/shields/sharp_mip/presets.json > /dev/null
node scripts/check-product-records.mjs
```
