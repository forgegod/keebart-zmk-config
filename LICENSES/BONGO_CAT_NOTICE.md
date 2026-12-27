# Bongo Cat Artwork Notice (Non-MIT / External Reference Only)

This notice documents the provenance and usage terms for the **Bongo Cat**
artwork referenced by `central_bongo_cat` (external repository:
`forgegod/dsifry-nice-view-mod` @ `5f328cce749b2760cb61dcac30db29432685af69`,
file `boards/shields/nice_view_custom/widgets/bongocatart.c`).

## Zero Vendored Bytes

- **No Bongo Cat sprite bitmaps are stored or redistributed** in
  `keebart-zmk-config` or `katafoxi-keymap-editor-extended`.
- The surrounding code in `forgegod/dsifry-nice-view-mod` carries a root
  **MIT License** (`Copyright (c) 2024 GPeye`), but the Bongo Cat bitmaps
  added in commit `af722566` (`2025-03-03`) contain no copyright or license
  header granting MIT or copyleft redistribution rights.

## Original Attribution & Terms

- **Original cat drawing / animation:** `@StrayRogue` ("Stray"), 2018.
- **Bongo drums / viral meme adaptation:** `@DitzyFlama`, 2018.
- **Terms:** Rights in the original artwork remain with the original creators.
  Community/personal non-commercial keyboard projects commonly use Bongo Cat
  with explicit attribution to `@StrayRogue` and `@DitzyFlama`.
- **Commercial use:** Formal permission or licensing from the original
  rightsholder(s) is required before any commercial use or redistribution.
- **Relicensing disclaimer:** This repository does **not** relicense third-party
  Bongo Cat artwork under MIT or any copyleft license (such as GPL or CC-BY-SA).

## Repository Policy

- **Shipped preset (`central_bongo_cat`):** As of 2026-12-27, the repository
  implements `central_bongo_cat` using four **original MIT-licensed** replacement
  frames in `boards/shields/sharp_mip/widgets/bongo_cat_art.c` (`presets.json`
  records `implemented: true`, `license.cleared: true` for those original frames
  only).
- **External artwork remains excluded:** This notice and the MIT-vendoring
  exclusion (`cleared: false`) continue to apply solely to the unvendored
  external `dsifry/nice-view-mod` `bongocatart.c` artwork credited to
  `@StrayRogue` and `@DitzyFlama`.
- Only original, CC0, or MIT-licensed replacement sprites (`68x40`, 1-bit) may
  be vendored directly into this repository or bundled as editor previews.
