# Third-Party Notices

The root [LICENSE](LICENSE) covers original repository contributions. Upstream
copyright notices and license terms continue to apply to third-party files
and artwork and must accompany their redistribution.

## Sharp MIP source and artwork inventory

Paths in both Sharp MIP tables are relative to `boards/shields/sharp_mip/`.
The baseline nice!view files first entered Keebart history at
`595bb7192ecec167b912a35dac6d1fe9ec7e9a40` as `nice_view_disp`. The ZMK
revisions identify verified upstream sources. The reference audit below records
the earlier review. This inventory records the material now in the repository.

| File or bundled artwork | SPDX license | Copyright | Source revision |
| --- | --- | --- | --- |
| `widgets/art.c` (Balloon and Mountain, including rotated variants) | `MIT` | 2023 Collin Hodge, 2023 The ZMK Contributors | [ZMK nice!view artwork](https://github.com/zmkfirmware/zmk/blob/18a2b76bf085249e9d650d6664d32931c56dc7b7/app/boards/shields/nice_view/widgets/art.c) at `18a2b76bf085249e9d650d6664d32931c56dc7b7` |
| `custom_status_screen.c`, `widgets/status.c`, `widgets/status.h`, `widgets/peripheral_status.c`, `widgets/peripheral_status.h`, `widgets/util.c`, `widgets/util.h`, `widgets/bolt.c` (charge bolt bitmap), `Kconfig.defconfig` | `MIT` | 2023 The ZMK Contributors | [ZMK nice!view custom widgets](https://github.com/zmkfirmware/zmk/commit/18a2b76bf085249e9d650d6664d32931c56dc7b7) at `18a2b76bf085249e9d650d6664d32931c56dc7b7` |
| `Kconfig.shield`, `sharp_mip.overlay` | `MIT` | 2022 The ZMK Contributors | [ZMK nice!view shield](https://github.com/zmkfirmware/zmk/tree/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/boards/shields/nice_view), verified at `edf5c0814fd3ea202e43aad2d68fd32e882a518c` (ZMK `v0.3`) |
| `CMakeLists.txt`, `README.md`, `sharp_mip.conf`, `sharp_mip.zmk.yml` (nice!view baseline portions) | `MIT` | 2020 The ZMK Contributors (upstream root license) | [ZMK nice!view shield](https://github.com/zmkfirmware/zmk/tree/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/boards/shields/nice_view), verified at `edf5c0814fd3ea202e43aad2d68fd32e882a518c` (ZMK `v0.3`) |
| `widgets/art_urchin.c` (Corro frames `corro01`–`corro12`) | `MIT` | 2023 Collin Hodge, 2023 The ZMK Contributors, 2024 GPeye | `forgegod/GPeye-urchin-peripheral-animation` at `8b79464acfa8bb4c668e53049ad28b57889f2fe1` |
| `widgets/central_styles/strata.c` (renderer and the Bluetooth, linked, unlinked, pairing, profile, active profile, battery, and charging icons) | `MIT` | 2026 am | `forgegod/am-nice-view-strata` at `e7f18e2097600fa5d8226dd572cb869d703bf487` |
| `widgets/central_styles/strata.c` (embedded USB icon) | `MIT` | 2019 Gerrit Halfmann | Imported through Strata at `e7f18e2097600fa5d8226dd572cb869d703bf487`. The bitmap matches the [Pixelarticons USB SVG](https://github.com/halfmage/pixelarticons/blob/c7ea6a2f390dfb586e1b3c7b0fb40d7de009034b/svg/usb.svg) at `c7ea6a2f390dfb586e1b3c7b0fb40d7de009034b`. |
| `widgets/modifiers_status.c`, `widgets/modifiers_status.h`, `widgets/hid_indicators_status.c`, `widgets/hid_indicators_status.h` (modifier and lock state and event logic) | `MIT` | 2024 The ZMK Contributors, 2024 Marcos Chow Castro | `forgegod/mctechnology17-zmk-nice-oled` at `84a98807fd97f8930859d1eb633966aaec17b72a`. The Sharp MIP widgets use their own text rendering. |

### Original Sharp MIP implementations

| File | SPDX license | Copyright | Keebart introduction commit and provenance |
| --- | --- | --- | --- |
| `widgets/bongo_cat_art.c` | `MIT` | 2026 keebart-zmk-config Contributors | `72be5237c0fab45e5f777875286689caa6199124`. Original pixel art for `central_bongo_cat`. Four 68×40 frames show a striped kitten playing two laced drums. |
| `src/raw_hid_telemetry.c`, `src/raw_hid_telemetry.h`, `widgets/raw_hid_status.c`, `widgets/raw_hid_status.h` | `MIT` | 2026 keebart-zmk-config Contributors | `b2c1d78fbf465a2baf6df489305be8a7b8e3ba07`. Clean-room implementation of the wire format documented from `forgegod/zzeneg-qmk-hid-host` at `fceaea1c81887fcb869662c7a62b065083166273`. |
| `widgets/central_styles/compact.c`, `widgets/central_styles/compact.h` | `MIT` | 2026 keebart-zmk-config Contributors | `57b106f57502abde931479ed095ccca44d864601`. Clean-room implementation with original procedural artwork. |
| `widgets/rgb_control_overlay.c`, `widgets/rgb_control_overlay.h` | `MIT` | 2026 keebart-zmk-config Contributors | `3d78bc91bae8a5edfc6bad22bf53b3c775f1ad72`. Original overlay using the ZMK RGB underglow API. |
| `src/sharp_mip_behavior.c`, `dts/bindings/behaviors/zmk,behavior-sharp-mip-art-next.yaml` | `MIT` | 2026 The ZMK Contributors (file notices) | `8f6fb85621bbb88ad05fa8ee4b8b9bc784927756`. Runtime artwork switcher introduced in this repository. |

### Drumming cat artwork

As of 2026-12-27, `central_bongo_cat` uses original MIT replacement artwork. The manifest's
`license.cleared` flag covers only the four new frames. The [historical
attribution notice](LICENSES/BONGO_CAT_NOTICE.md) and its exclusion from MIT
vendoring apply to the external artwork credited to @StrayRogue and @DitzyFlama.
No bitmaps from `dsifry/nice-view-mod` (`bongocatart.c`) or other third-party
cat sprites are vendored.

### Pixel Operator fonts

The two CC0-1.0 font conversions supply the glyphs for WPM Gauge and Battery
Minimal. The three alternative styles draw their layouts and indicators
procedurally. Bold Type uses LVGL’s built-in fonts.

**Pixel Operator Mono** is bundled at `widgets/central_styles/fonts/pixel_operator_mono.c` from `forgegod/M165437-nice-view-gem` at `7794ebf7f75d7e16cb05240bcffe6c5a45ef5b44`.

```c
/*******************************************************************************
 * Size: 16 px
 * Bpp: 1
 * Opts: --font PixelOperatorMono.ttf --size 16 --format lvgl --bpp 1 --range 0x20-0x7F
 *--no-compress -o pixel_operator_mono.c
 *
 * Released by Jayvee Enaguas (HarvettFox96) <harvettfox96 [at] protonmail [dot] com>
 * licensed under a Creative Commons Zero (CC0) 1.0 <https://creativecommons.org/licenses/zero/1.0/>
 * (c) 2009-2018.
 ******************************************************************************/
```

**Pixel Operator Mono Bold** is bundled at `widgets/central_styles/fonts/pixel_operator_mono_bold.c` from `forgegod/infely-nice-view-battery` at `a9ebccd6309e21525577dc35fea4eb107bda7cd1`.

```c
/*******************************************************************************
 * Size: 16 px
 * Bpp: 1
 * Opts: --bpp 1 --size 16 --no-compress --font PixelOperatorMono-Bold.ttf
 *       --range 0x20-0x7F --format lvgl -o font.c
 *
 * Released by Jayvee Enaguas (HarvettFox96) <harvettfox96 [at] protonmail [dot] com>
 * licensed under a Creative Commons Zero (CC0) 1.0 <https://creativecommons.org/licenses/zero/1.0/>
 * (c) 2009-2018.
 ******************************************************************************/
```

### Other tracked attributions

The board and keymap files below retain `MIT` headers crediting The ZMK
Contributors. The copyright year is 2021 for `board.cmake` and 2020 for the
other files in the table. The original upstream template commits are
unrecorded. The listed SHAs identify the first tracked versions at these
paths in Keebart history.

| Board or keymap paths | Keebart revision |
| --- | --- |
| `boards/arm/corne_choc_pro/` files with ZMK copyright headers | `3dfcef1366beb831bc4d4240747d8ec41a6d98da` |
| `boards/arm/piantor_pro_bt/` files with ZMK copyright headers | `cb34971a7620ca1c8fc7c51159a77bce6fb76287` |
| `boards/arm/sofle_choc_pro/` files with ZMK copyright headers, and `config/sofle_choc_pro.keymap` | `595bb7192ecec167b912a35dac6d1fe9ec7e9a40` |
| `config/corne_choc_pro.keymap` | `5521d77255ebec35b450c7dc2af74b961b248818` |
| `config/piantor_pro_bt.keymap` | `23c3d738c68211c94a6a10b62f870fdf788d3b2f` |
| `boards/arm/corne_choc_pro_5col/` and `boards/arm/piantor_pro_bt_5col/` files with ZMK copyright headers, and matching `config/*_5col.keymap` files for the two non-DE targets | `e0494d5c5ae8a69327d709d4eb8330537b2670ef` |
| `boards/arm/corne_choc_pro_de/` and `boards/arm/corne_choc_pro_de_5col/` files with ZMK copyright headers, and their matching `config/` keymaps | `b15ec246edf38905abceb2dadacd6603ade8b7fa` |
| `boards/arm/piantor_pro_bt_de/` and `boards/arm/sofle_choc_pro_de/` files with ZMK copyright headers, and their matching `config/` keymaps | `eb0290f016712332c2ecd66f3a92f5258e0da372` |
| `boards/arm/sofle_choc_pro_de_art/` files with ZMK copyright headers, and `config/sofle_choc_pro_de_art.keymap` | `421ba302c42c6e1e9536b1a07712e110995b0afe` |

The generated host layout files under
`host_keymap/keymaps/sofle_choc_pro_de.keymap/` first appeared at
`65e4a4517deb81ccf5a022a1a3a94d8ef48ec8c1`. The Windows export
`windows/en.klc` records `(c) 2026 keymap-editor`. The exports carry no
separate SPDX identifier or upstream generator revision.

### ZMK license

Verbatim text of the [ZMK root license](https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/LICENSE).

```text
MIT License

Copyright (c) 2020 The ZMK Contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## GPeye-urchin-peripheral-animation (`boards/shields/sharp_mip/widgets/art_urchin.c`)

Ported from `forgegod/GPeye-urchin-peripheral-animation` at commit `8b79464acfa8bb4c668e53049ad28b57889f2fe1`.

Source file header also carries:

- `Copyright (c) 2023 Collin Hodge`
- `Copyright (c) 2023 The ZMK Contributors`
- `SPDX-License-Identifier: MIT`

Original repository root `LICENSE`:

```text
MIT License

Copyright (c) 2024 GPeye

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Central Status Screen and Add-On Reference Audit

This audit records source provenance for the Sharp MIP manifest and reserves reuse to the scopes listed below. No audited fork's code, fonts, or artwork was imported with this change.

### forgegod/am-nice-view-strata

Pinned revision `e7f18e2097600fa5d8226dd572cb869d703bf487`.

- **Code cleared.** The root MIT grant covers the Strata widget and drawing code.
- **Fonts.** None. `src/strata/draw.c` plots pixels from the bundled assets.
- **Artwork cleared for runtime icons.** `src/strata/assets/icons.txt` is the source for `src/strata/assets.c` and `src/strata/assets_list.h`, generated with `scripts/gen_assets.py`. It identifies `usb` as Pixelarticons and credits `bluetooth`, `linked`, `unlinked`, `pairing`, `profile`, `profile_active`, `battery`, and `charging` as drawn for Strata. The root MIT text below includes the USB attribution. README screenshots and GIFs are outside the cleared scope.

Verbatim text of the repository root `LICENSE`.

```text
MIT License

Copyright (c) 2026 am

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

---

The USB icon is from Pixelarticons (https://github.com/halfmage/pixelarticons),
MIT License, Copyright (c) 2019 Gerrit Halfmann.
```

### forgegod/M165437-nice-view-gem

Pinned revision `7794ebf7f75d7e16cb05240bcffe6c5a45ef5b44`.

- **Code cleared.** The root MIT grant covers the widget code.
- **Font cleared.** `boards/shields/nice_view_gem/assets/pixel_operator_mono.c` converts `PixelOperatorMono.ttf` to a 16 px, 1-bit LVGL font. Its header and the README state CC0 1.0. The clone has no separate font license file or font binary.
- **Artwork uncleared.** `assets/images.c` contains bolt, Bluetooth, USB, gauge, grid, and profile bitmaps. The README credits Teenage Engineering's TX-6 and acknowledges possible pixel reuse. `assets/crystal.c` has 16 frames credited in the README to Trixelized, who lent the art to the project. Neither generated asset file carries a provenance or license header, and the credits provide no explicit redistribution grant. Exclude both sets and the preview image.

Verbatim Pixel Operator attribution from the generated Gem font header.

```text
 * Released by Jayvee Enaguas (HarvettFox96) <harvettfox96 [at] protonmail [dot] com>
 * licensed under a Creative Commons Zero (CC0) 1.0 <https://creativecommons.org/licenses/zero/1.0/>
 * (c) 2009-2018.
```

Verbatim text of the repository root `LICENSE`.

```text
MIT License

Copyright (c) 2024 Michael Schmidt-Voigt

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### forgegod/infely-nice-view-battery

Pinned revision `a9ebccd6309e21525577dc35fea4eb107bda7cd1`.

- **Code cleared.** The root MIT grant covers the widget and the LVGL drawing logic for the charge fill and outlined text.
- **Font cleared.** `boards/shields/nice_view_battery/assets/font.c` converts `PixelOperatorMono-Bold.ttf` to a 16 px, 1-bit LVGL font. Its header carries the CC0 attribution reproduced above.
- **Artwork uncleared.** The shield's `assets/{battery,battery_mask,bolt,bt,bt_disconnected,layer,link,link_disconnected,profile,profile_active,unbound,usb}.c` files contain indexed bitmaps with no asset copyright or license headers. The README shows the layout without identifying the bitmaps' authorship or reuse terms. Exclude these bitmaps and the preview photos.

Verbatim text of the repository root `LICENSE`.

```text
MIT License

Copyright (c) 2024 Oleksandr Vasyliev

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### forgegod/kevinpastor-nice-view-elemental

Pinned revision `69c2ecd56b0b870ddb94b79110ef5a2152ca4a3a`.

- **Code cleared.** The root MIT grant covers the rendering and listener code, including the procedural battery drawing in `src/utils/draw_battery.c` under the shield.
- **Fonts uncleared.** The generated headers name `Custom Font.woff` for `custom_font_22.c` and `custom_font_44.c`, `Custom Font Outline.ttf` for `custom_font_outline.c`, and `Custom Font Shadow.ttf` for `custom_font_shadow.c`. All four C files and their matching headers lack font license statements. The README credits PixelForge and LVGL conversion, and the outline and shadow source comments mention Photopea sizing. The original font files and an attributable license for the glyphs are absent.
- **Artwork uncleared.** The seven `src/images/background_0.c` through `background_6.c` files and `bluetooth_logo.c`, `bluetooth_logo_outlined.c`, `bluetooth_searching.c`, and `usb_logo.c` have matching declaration headers and no per-asset provenance or license notice. The README describes pixel drawing, Photopea, and LVGL's image converter without identifying a grant for individual assets. Exclude these files and the README PNGs and GIF.

Verbatim text of the repository root `LICENSE`.

```text
MIT License

Copyright (c) 2024 Kevin Pastor

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### forgegod/mctechnology17-zmk-nice-oled

Pinned revision `84a98807fd97f8930859d1eb633966aaec17b72a`.

- **Modifier and HID lock code cleared within scope.** The `widgets/modifiers.c`, `widgets/modifiers.h`, `widgets/hid_indicators.c`, and `widgets/hid_indicators.h` headers under `boards/shields/nice_oled/` each identify `Copyright (c) 2024 The ZMK Contributors` and `SPDX-License-Identifier: MIT`. Clearance covers modifier and lock state and event logic.
- **OLED fonts excluded.** `src/fonts/pixel_operator_mono_16.c` carries the CC0 attribution reproduced above. The bundled `PixelOperatorMono.ttf` embeds SIL OFL 1.1 metadata, creating a provenance discrepancy with the 16 px conversion. The 8, 12, and 22 px generated files identify the input TTF but contain only conversion metadata. Their source version and grant have not been verified. `Jurassic_Park.ttf` embeds the credit `by Jens R. Ziehn` with no verified license grant. The planned add-ons use baseline LVGL fonts.
- **OLED artwork excluded.** `assets/modifiers_sym.c` carries `Copyright (c) 2024 The ZMK Contributors` and `SPDX-License-Identifier: MIT`. `assets/modifiers_270.c` and its declaration header have no asset provenance or license notice. The add-on scope uses original text labels and excludes the modifier bitmaps, the Luna and Bongo Cat sprites and associated animation branches, and other OLED artwork.
- **Raw HID firmware uncleared.** The source is built locally from `src/raw_hid/events.c`, `hid.c`, `hog.c` (optional BLE), and `usb_hid.c`, with `include/raw_hid/events.h`, `hid.h`, and `raw_hid.h`. All seven files lack copyright and SPDX headers. The root README and `ZMK_RAW_HID/README-ZMK_RAW_HID.md` explicitly say the Raw HID implementation was ported from `zzeneg/zmk-raw-hid` and `zzeneg/zmk-nice-view-hid`. The root README lists `badjeff/zmk-hid-io` among broader credits. The Raw HID files contain no direct attribution for any of the three. The cited ports lack confirmed upstream grants. Exclude the firmware implementation, related weather and media widget code, and bundled host binaries and applet icon under `ZMK_RAW_HID/`.

Verbatim copyright, license description, and license URL from `PixelOperatorMono.ttf`.

```text
Released by Jayvee Enaguas (HarvettFox96) <harvettfox96[nospam]tuta.io>, licensed under the SIL OFL 1.1 <http://scripts.sil.org/OFL>.
SIL Open Font License 1.1
http://scripts.sil.org/OFL
```

Verbatim text of the repository root `LICENSE`.

```text
MIT License

Copyright (c) 2024 Marcos Chow Castro

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### forgegod/zzeneg-qmk-hid-host

Pinned revision `fceaea1c81887fcb869662c7a62b065083166273`.

- **Host code cleared.** The standalone Rust companion is MIT under the root license. The pinned app is the source of the protocol audit in `docs/display-combinations.md`. Clearance covers the app's own source. Cargo dependencies retain their respective licenses.
- **Fonts and artwork.** No bundled font or artwork files. The app pin supplies no license grant for the OLED firmware port or its distribution bundles.

Verbatim text of the repository root `LICENSE`.

```text
MIT License

Copyright (c) 2023 Evgenii Vilkov

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### forgegod/mctechnology17-zmk-peripheral-status-sync

Pinned revision `fc84b4a4b806cb0b7ddb7b9d01f69e82708aece1` (branch `zmk-v0.3`).

- **License basis:** Verified per-file SPDX headers across **26 of 26** `.c` and `.h` source files (`Copyright (c) 2026 Marcos Chow Castro`, `SPDX-License-Identifier: MIT`, zero missing). `Kconfig` carries the same header.
- **Root `LICENSE` note:** No standalone root `LICENSE` file exists on `zmk-v0.3` @ `fc84b4a4b806cb0b7ddb7b9d01f69e82708aece1` (HTTP 404); clearance rests on the per-file `SPDX-License-Identifier: MIT` declarations.
- **Integration posture:** Wired strictly as a pinned opt-in west module (`zmk-peripheral-status-sync` in `config/west.yml`). All sync fields default to `n`.

### Reference-only exclusions

The following sources have no root LICENSE in the reference inventory. Code and assets from these sources are excluded.

- `zzeneg/zmk-raw-hid` and `badjeff/zmk-hid-io`.
- `forgegod/zzeneg-zmk-nice-view-hid`, the reference fork of `zzeneg/zmk-nice-view-hid`.
- `haerttrich/zmk-nice-custom`.
- `Keebart/display-presets`, for the Compact style. The paired catalog below relies on separate community licenses.

## Keebart paired presets

The two ABI headers (`mip_preset.h`, `mip_canvas.h`) and `presets/keebart_horizon/preset.c`
in [keebart_presets](boards/shields/sharp_mip/keebart_presets/) come from
[Keebart/zmk-config](https://github.com/Keebart/zmk-config/tree/cd98db39164f61fb94646432bb9293331dce58db/boards/shields/sharp_mip/display)
on `keebart-studio` at `cd98db39164f61fb94646432bb9293331dce58db` under its
[root MIT license](https://github.com/Keebart/zmk-config/blob/cd98db39164f61fb94646432bb9293331dce58db/LICENSE).

West fetches the nine community designs from [zmkee/keebart-display-presets](https://github.com/zmkee/keebart-display-presets/tree/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community)
at `699909b08b70ac8bfe2d445a198482fd2893961f`. Each linked license covers its own folder, subject
to the artwork exceptions below. The repository's tools, SDK and official presets
are outside these grants.

### MIT License

The following copyright notices share the permission notice and disclaimer below.

| Source | Copyright notice |
| --- | --- |
| Sharp MiP ABI and `keebart_horizon` | Copyright (c) 2026 Keebart |
| [`famyliar`](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/famyliar/LICENSE) | Copyright (c) 2026 Kaaybi |
| [`forest_friends`](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/forest_friends/LICENSE) | Copyright (c) 2026 nahradnik |
| [`frog_pond`](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/frog_pond/LICENSE) | Copyright (c) 2026 tidey1 |
| [`keebart_worldwave`](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/keebart_worldwave/LICENSE) | Copyright (c) 2026 Worldwave<br>Copyright (c) 2026 Keebart (parts taken from Keebart Horizon) |
| [`keebart_worldwave_crab`](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/keebart_worldwave_crab/LICENSE) | Copyright (c) 2026 Worldwave<br>Copyright (c) 2026 Keebart (parts taken from Keebart Horizon) |
| [`rolling`](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/rolling/LICENSE) | Copyright (c) 2026 am-zed |
| [`unix`](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/unix/LICENSE) | Copyright (c) 2026 am-zed |
| [`vim`](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/vim/LICENSE) | Copyright (c) 2026 am-zed |
| [`z16068`](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/z16068/LICENSE) | Copyright (c) 2026 am-zed |

```text
Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### Worldwave artwork exceptions

The notices for [`keebart_worldwave`](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/keebart_worldwave/NOTICE.md)
and [`keebart_worldwave_crab`](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/keebart_worldwave_crab/NOTICE.md)
credit Keebart Horizon for parts of the drawing code and the lock icons (MIT).
Both exclude the reserved works and nebula images from their MIT grants.

#### Reserved works in both presets

Copyright (c) 2026 Worldwave. All rights reserved, except for the permission given here.

**What this covers:** the shapes of the Worldwave symbol and of the Worldwave typefaces, including Worldwave Pixel 2027, and text written by Worldwave. In `sharp_mip/preset.c` this is everything between the marks `BEGIN reserved` and `END reserved`, and what the design draws from it. The code that draws them is under the MIT License.

**What everyone may do:** copy, compile, run, host, show and distribute these works as part of this preset. This applies in source and compiled form, worldwide, free of charge and without a time limit. It includes Keebart's repository and its forks, the simulator, the contest, Keebart Studio, keyboard firmware, and previews and screenshots of them. Keebart and contributors may fix and adapt the rest of the preset, and convert the reserved works as far as that is technically necessary, as long as they look and read the same.

**What needs written permission from Worldwave:** using the reserved works outside this preset, in other works or in a changed form.

**Name and marks:** nothing in this folder, the MIT License included, gives the right to use the Worldwave name, symbol or typefaces as a trademark, or to present other work as Worldwave's or as approved by Worldwave.

#### `keebart_worldwave` photo credit

The nebula on the right screen was made from the photo [M42: The Orion Nebula Wide](https://noirlab.edu/public/images/noao-m42steinberg/), credit KPNO/NOIRLab/NSF/AURA/Ryan Steinberg and Family/Adam Block, licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Changes: cropped, turned, reduced to 68 × 160 pixels and redrawn as black and white dither, with stars added. The arrays `NEBULA` and `NEBULA_SHADED` in `sharp_mip/preset.c` are adapted from it and stay under CC BY 4.0.

#### `keebart_worldwave_crab` photo credit

The nebula on the right screen was made from the photo [Crab Nebula (MIRI and NIRCam image)](https://esawebb.org/images/weic2417a/), credit NASA, ESA, CSA, STScI, T. Temim (Princeton University), licensed under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Changes by Worldwave: cropped, turned, reduced to 68 × 160 pixels and redrawn as black and white dither, with the main filaments and some of the finer threads, and with stars at the places of some of the brightest ones in the photo. The rings and the jet of the pulsar are drawn larger than in the photo, after the shape seen by Chandra (NASA/CXC/SAO) and Webb. The arrays `NEBULA`, `LINES`, `NEBULA_FAR` and `FLOW` in `sharp_mip/preset.c` are adapted from it and stay under CC BY 4.0. ESA/Webb, NASA and the others named here do not endorse this design.

### z16068 icon exceptions

The MIT grant covers am-zed's own contributions. It excludes the SDK and the
third-party icons identified in [CREDITS.md](https://github.com/zmkee/keebart-display-presets/blob/699909b08b70ac8bfe2d445a198482fd2893961f/presets/community/z16068/CREDITS.md).

The bitmaps in `sharp_mip/preset.c` were rasterized from Nerd Fonts
(https://github.com/ryanoasis/nerd-fonts) glyphs: resized and converted to 1-bit.

| Bitmap | Glyph | Source | Redistribution terms |
| --- | --- | --- | --- |
| `ICON_BOLT` | U+F0E7 bolt | Font Awesome, Fonticons, Inc. / Dave Gandy (https://fontawesome.com) | SIL OFL 1.1 (font files), CC BY 4.0 (SVG icons): `licenses/FontAwesome.txt` |
| `ICON_GUI`, `ICON_CTRL`, `ICON_ALT`, `ICON_SHIFT` | U+F0633 to U+F0636 | Material Design Icons, Pictogrammers (https://pictogrammers.com) | Apache 2.0: `licenses/MaterialDesignIcons.txt`, `licenses/Apache-2.0.txt` |

These files keep their upstream terms; the MIT license in `LICENSE` does not
relicense them.

<details>
<summary>z16068/licenses/Apache-2.0.txt</summary>

```text

                                 Apache License
                           Version 2.0, January 2004
                        http://www.apache.org/licenses/

   TERMS AND CONDITIONS FOR USE, REPRODUCTION, AND DISTRIBUTION

   1. Definitions.

      "License" shall mean the terms and conditions for use, reproduction,
      and distribution as defined by Sections 1 through 9 of this document.

      "Licensor" shall mean the copyright owner or entity authorized by
      the copyright owner that is granting the License.

      "Legal Entity" shall mean the union of the acting entity and all
      other entities that control, are controlled by, or are under common
      control with that entity. For the purposes of this definition,
      "control" means (i) the power, direct or indirect, to cause the
      direction or management of such entity, whether by contract or
      otherwise, or (ii) ownership of fifty percent (50%) or more of the
      outstanding shares, or (iii) beneficial ownership of such entity.

      "You" (or "Your") shall mean an individual or Legal Entity
      exercising permissions granted by this License.

      "Source" form shall mean the preferred form for making modifications,
      including but not limited to software source code, documentation
      source, and configuration files.

      "Object" form shall mean any form resulting from mechanical
      transformation or translation of a Source form, including but
      not limited to compiled object code, generated documentation,
      and conversions to other media types.

      "Work" shall mean the work of authorship, whether in Source or
      Object form, made available under the License, as indicated by a
      copyright notice that is included in or attached to the work
      (an example is provided in the Appendix below).

      "Derivative Works" shall mean any work, whether in Source or Object
      form, that is based on (or derived from) the Work and for which the
      editorial revisions, annotations, elaborations, or other modifications
      represent, as a whole, an original work of authorship. For the purposes
      of this License, Derivative Works shall not include works that remain
      separable from, or merely link (or bind by name) to the interfaces of,
      the Work and Derivative Works thereof.

      "Contribution" shall mean any work of authorship, including
      the original version of the Work and any modifications or additions
      to that Work or Derivative Works thereof, that is intentionally
      submitted to Licensor for inclusion in the Work by the copyright owner
      or by an individual or Legal Entity authorized to submit on behalf of
      the copyright owner. For the purposes of this definition, "submitted"
      means any form of electronic, verbal, or written communication sent
      to the Licensor or its representatives, including but not limited to
      communication on electronic mailing lists, source code control systems,
      and issue tracking systems that are managed by, or on behalf of, the
      Licensor for the purpose of discussing and improving the Work, but
      excluding communication that is conspicuously marked or otherwise
      designated in writing by the copyright owner as "Not a Contribution."

      "Contributor" shall mean Licensor and any individual or Legal Entity
      on behalf of whom a Contribution has been received by Licensor and
      subsequently incorporated within the Work.

   2. Grant of Copyright License. Subject to the terms and conditions of
      this License, each Contributor hereby grants to You a perpetual,
      worldwide, non-exclusive, no-charge, royalty-free, irrevocable
      copyright license to reproduce, prepare Derivative Works of,
      publicly display, publicly perform, sublicense, and distribute the
      Work and such Derivative Works in Source or Object form.

   3. Grant of Patent License. Subject to the terms and conditions of
      this License, each Contributor hereby grants to You a perpetual,
      worldwide, non-exclusive, no-charge, royalty-free, irrevocable
      (except as stated in this section) patent license to make, have made,
      use, offer to sell, sell, import, and otherwise transfer the Work,
      where such license applies only to those patent claims licensable
      by such Contributor that are necessarily infringed by their
      Contribution(s) alone or by combination of their Contribution(s)
      with the Work to which such Contribution(s) was submitted. If You
      institute patent litigation against any entity (including a
      cross-claim or counterclaim in a lawsuit) alleging that the Work
      or a Contribution incorporated within the Work constitutes direct
      or contributory patent infringement, then any patent licenses
      granted to You under this License for that Work shall terminate
      as of the date such litigation is filed.

   4. Redistribution. You may reproduce and distribute copies of the
      Work or Derivative Works thereof in any medium, with or without
      modifications, and in Source or Object form, provided that You
      meet the following conditions:

      (a) You must give any other recipients of the Work or
          Derivative Works a copy of this License; and

      (b) You must cause any modified files to carry prominent notices
          stating that You changed the files; and

      (c) You must retain, in the Source form of any Derivative Works
          that You distribute, all copyright, patent, trademark, and
          attribution notices from the Source form of the Work,
          excluding those notices that do not pertain to any part of
          the Derivative Works; and

      (d) If the Work includes a "NOTICE" text file as part of its
          distribution, then any Derivative Works that You distribute must
          include a readable copy of the attribution notices contained
          within such NOTICE file, excluding those notices that do not
          pertain to any part of the Derivative Works, in at least one
          of the following places: within a NOTICE text file distributed
          as part of the Derivative Works; within the Source form or
          documentation, if provided along with the Derivative Works; or,
          within a display generated by the Derivative Works, if and
          wherever such third-party notices normally appear. The contents
          of the NOTICE file are for informational purposes only and
          do not modify the License. You may add Your own attribution
          notices within Derivative Works that You distribute, alongside
          or as an addendum to the NOTICE text from the Work, provided
          that such additional attribution notices cannot be construed
          as modifying the License.

      You may add Your own copyright statement to Your modifications and
      may provide additional or different license terms and conditions
      for use, reproduction, or distribution of Your modifications, or
      for any such Derivative Works as a whole, provided Your use,
      reproduction, and distribution of the Work otherwise complies with
      the conditions stated in this License.

   5. Submission of Contributions. Unless You explicitly state otherwise,
      any Contribution intentionally submitted for inclusion in the Work
      by You to the Licensor shall be under the terms and conditions of
      this License, without any additional terms or conditions.
      Notwithstanding the above, nothing herein shall supersede or modify
      the terms of any separate license agreement you may have executed
      with Licensor regarding such Contributions.

   6. Trademarks. This License does not grant permission to use the trade
      names, trademarks, service marks, or product names of the Licensor,
      except as required for reasonable and customary use in describing the
      origin of the Work and reproducing the content of the NOTICE file.

   7. Disclaimer of Warranty. Unless required by applicable law or
      agreed to in writing, Licensor provides the Work (and each
      Contributor provides its Contributions) on an "AS IS" BASIS,
      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or
      implied, including, without limitation, any warranties or conditions
      of TITLE, NON-INFRINGEMENT, MERCHANTABILITY, or FITNESS FOR A
      PARTICULAR PURPOSE. You are solely responsible for determining the
      appropriateness of using or redistributing the Work and assume any
      risks associated with Your exercise of permissions under this License.

   8. Limitation of Liability. In no event and under no legal theory,
      whether in tort (including negligence), contract, or otherwise,
      unless required by applicable law (such as deliberate and grossly
      negligent acts) or agreed to in writing, shall any Contributor be
      liable to You for damages, including any direct, indirect, special,
      incidental, or consequential damages of any character arising as a
      result of this License or out of the use or inability to use the
      Work (including but not limited to damages for loss of goodwill,
      work stoppage, computer failure or malfunction, or any and all
      other commercial damages or losses), even if such Contributor
      has been advised of the possibility of such damages.

   9. Accepting Warranty or Additional Liability. While redistributing
      the Work or Derivative Works thereof, You may choose to offer,
      and charge a fee for, acceptance of support, warranty, indemnity,
      or other liability obligations and/or rights consistent with this
      License. However, in accepting such obligations, You may act only
      on Your own behalf and on Your sole responsibility, not on behalf
      of any other Contributor, and only if You agree to indemnify,
      defend, and hold each Contributor harmless for any liability
      incurred by, or claims asserted against, such Contributor by reason
      of your accepting any such warranty or additional liability.

   END OF TERMS AND CONDITIONS

   APPENDIX: How to apply the Apache License to your work.

      To apply the Apache License to your work, attach the following
      boilerplate notice, with the fields enclosed by brackets "[]"
      replaced with your own identifying information. (Don't include
      the brackets!)  The text should be enclosed in the appropriate
      comment syntax for the file format. We also recommend that a
      file or class name and description of purpose be included on the
      same "printed page" as the copyright notice for easier
      identification within third-party archives.

   Copyright [yyyy] [name of copyright owner]

   Licensed under the Apache License, Version 2.0 (the "License");
   you may not use this file except in compliance with the License.
   You may obtain a copy of the License at

       http://www.apache.org/licenses/LICENSE-2.0

   Unless required by applicable law or agreed to in writing, software
   distributed under the License is distributed on an "AS IS" BASIS,
   WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
   See the License for the specific language governing permissions and
   limitations under the License.
```

</details>

<details>
<summary>z16068/licenses/FontAwesome.txt</summary>

```text
Fonticons, Inc. (https://fontawesome.com)

--------------------------------------------------------------------------------

Font Awesome Free License

Font Awesome Free is free, open source, and GPL friendly. You can use it for
commercial projects, open source projects, or really almost whatever you want.
Full Font Awesome Free license: https://fontawesome.com/license/free.

--------------------------------------------------------------------------------

# Icons: CC BY 4.0 License (https://creativecommons.org/licenses/by/4.0/)

The Font Awesome Free download is licensed under a Creative Commons
Attribution 4.0 International License and applies to all icons packaged
as SVG and JS file types.

--------------------------------------------------------------------------------

# Fonts: SIL OFL 1.1 License

In the Font Awesome Free download, the SIL OFL license applies to all icons
packaged as web and desktop font files.

Copyright (c) 2024 Fonticons, Inc. (https://fontawesome.com)
with Reserved Font Name: "Font Awesome".

This Font Software is licensed under the SIL Open Font License, Version 1.1.
This license is copied below, and is also available with a FAQ at:
http://scripts.sil.org/OFL

SIL OPEN FONT LICENSE
Version 1.1 - 26 February 2007

PREAMBLE
The goals of the Open Font License (OFL) are to stimulate worldwide
development of collaborative font projects, to support the font creation
efforts of academic and linguistic communities, and to provide a free and
open framework in which fonts may be shared and improved in partnership
with others.

The OFL allows the licensed fonts to be used, studied, modified and
redistributed freely as long as they are not sold by themselves. The
fonts, including any derivative works, can be bundled, embedded,
redistributed and/or sold with any software provided that any reserved
names are not used by derivative works. The fonts and derivatives,
however, cannot be released under any other type of license. The
requirement for fonts to remain under this license does not apply
to any document created using the fonts or their derivatives.

DEFINITIONS
"Font Software" refers to the set of files released by the Copyright
Holder(s) under this license and clearly marked as such. This may
include source files, build scripts and documentation.

"Reserved Font Name" refers to any names specified as such after the
copyright statement(s).

"Original Version" refers to the collection of Font Software components as
distributed by the Copyright Holder(s).

"Modified Version" refers to any derivative made by adding to, deleting,
or substituting — in part or in whole — any of the components of the
Original Version, by changing formats or by porting the Font Software to a
new environment.

"Author" refers to any designer, engineer, programmer, technical
writer or other person who contributed to the Font Software.

PERMISSION & CONDITIONS
Permission is hereby granted, free of charge, to any person obtaining
a copy of the Font Software, to use, study, copy, merge, embed, modify,
redistribute, and sell modified and unmodified copies of the Font
Software, subject to the following conditions:

1) Neither the Font Software nor any of its individual components,
in Original or Modified Versions, may be sold by itself.

2) Original or Modified Versions of the Font Software may be bundled,
redistributed and/or sold with any software, provided that each copy
contains the above copyright notice and this license. These can be
included either as stand-alone text files, human-readable headers or
in the appropriate machine-readable metadata fields within text or
binary files as long as those fields can be easily viewed by the user.

3) No Modified Version of the Font Software may use the Reserved Font
Name(s) unless explicit written permission is granted by the corresponding
Copyright Holder. This restriction only applies to the primary font name as
presented to the users.

4) The name(s) of the Copyright Holder(s) or the Author(s) of the Font
Software shall not be used to promote, endorse or advertise any
Modified Version, except to acknowledge the contribution(s) of the
Copyright Holder(s) and the Author(s) or with their explicit written
permission.

5) The Font Software, modified or unmodified, in part or in whole,
must be distributed entirely under this license, and must not be
distributed under any other license. The requirement for fonts to
remain under this license does not apply to any document created
using the Font Software.

TERMINATION
This license becomes null and void if any of the above conditions are
not met.

DISCLAIMER
THE FONT SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO ANY WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT
OF COPYRIGHT, PATENT, TRADEMARK, OR OTHER RIGHT. IN NO EVENT SHALL THE
COPYRIGHT HOLDER BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
INCLUDING ANY GENERAL, SPECIAL, INDIRECT, INCIDENTAL, OR CONSEQUENTIAL
DAMAGES, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF THE USE OR INABILITY TO USE THE FONT SOFTWARE OR FROM
OTHER DEALINGS IN THE FONT SOFTWARE.

--------------------------------------------------------------------------------

# Code: MIT License (https://opensource.org/licenses/MIT)

In the Font Awesome Free download, the MIT license applies to all non-font and
non-icon files.

Copyright 2024 Fonticons, Inc.

Permission is hereby granted, free of charge, to any person obtaining a copy of
this software and associated documentation files (the "Software"), to deal in the
Software without restriction, including without limitation the rights to use, copy,
modify, merge, publish, distribute, sublicense, and/or sell copies of the Software,
and to permit persons to whom the Software is furnished to do so, subject to the
following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

--------------------------------------------------------------------------------

# Attribution

Attribution is required by MIT, SIL OFL, and CC BY licenses. Downloaded Font
Awesome Free files already contain embedded comments with sufficient
attribution, so you shouldn't need to do anything additional when using these
files normally.

We've kept attribution comments terse, so we ask that you do not actively work
to remove them from files, especially code. They're a great way for folks to
learn about Font Awesome.

--------------------------------------------------------------------------------

# Brand Icons

All brand icons are trademarks of their respective owners. The use of these
trademarks does not indicate endorsement of the trademark holder by Font
Awesome, nor vice versa. **Please do not use brand logos for any purpose except
to represent the company, product, or service to which they refer.**
```

</details>

<details>
<summary>z16068/licenses/MaterialDesignIcons.txt</summary>

```text
Pictogrammers Free License
--------------------------

This icon collection is released as free, open source, and GPL friendly by
the [Pictogrammers](http://pictogrammers.com/) icon group. You may use it
for commercial projects, open source projects, or anything really.

# Icons: Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
Some of the icons are redistributed under the Apache 2.0 license. All other
icons are either redistributed under their respective licenses or are
distributed under the Apache 2.0 license.

# Fonts: Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
All web and desktop fonts are distributed under the Apache 2.0 license. Web
and desktop fonts contain some icons that are redistributed under the Apache
2.0 license. All other icons are either redistributed under their respective
licenses or are distributed under the Apache 2.0 license.

# Code: MIT (https://opensource.org/licenses/MIT)
The MIT license applies to all non-font and non-icon files.
```

</details>

## Spatial RGB source

The renderer, coordinate tables, and compact LED indexing in `src/rgb/` are
adapted from the Keebart Studio branch at
`cd98db39164f61fb94646432bb9293331dce58db`. The source files are
`studio/render.c`, `studio/render.h`, `studio/coordinates*.h`, and the
`ksh_led()` function in `studio/physical/physical.c`. Copyright (c) 2026
Keebart. The source is licensed under the [MIT License](LICENSE).

The ZMK API adapter in `src/rgb/spatial_underglow.c` uses the settings layout
and API from `app/src/rgb_underglow.c` in
[ZMK v0.3](https://github.com/zmkfirmware/zmk/blob/v0.3/app/src/rgb_underglow.c).
Copyright (c) 2020 The ZMK Contributors, MIT License.
