# Third-Party Notices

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

### Reference-only exclusions

The following sources have no root LICENSE in the reference inventory. Code and assets from these sources are excluded.

- `zzeneg/zmk-raw-hid` and `badjeff/zmk-hid-io`.
- `forgegod/zzeneg-zmk-nice-view-hid`, the reference fork of `zzeneg/zmk-nice-view-hid`.
- `haerttrich/zmk-nice-custom`.
- `Keebart/display-presets`, used only as visual and UX inspiration for an original Compact style.
