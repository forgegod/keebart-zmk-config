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
- `Keebart/display-presets`, used only as visual and UX inspiration for an original Compact style.
