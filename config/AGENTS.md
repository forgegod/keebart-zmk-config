# West config

## Purpose

The west self path: manifest, keymaps, and per-keyboard conf files.

## Ownership

`west.yml`, `*.keymap`, `*.keymap.json`, `*.json`, and `*.conf`.

## Local Contracts

`west.yml` imports ZMK `v0.3` from `zmkfirmware`, project `zmk-unicode` from remote `forgegod`, repo-path `urob-zmk-unicode`, at revision `f03f730c03d54a2f2fb16c108311baa0ba33513a` (`v0.3.0-metadata.1`), opt-in external shield module `hammerbeam-slideshow` (`forgegod/GPeye-hammerbeam-slideshow` @ `9c16436efa4c87d19e2e4558927969c7ddd5851d`, zero frames vendored), and opt-in split status module `zmk-peripheral-status-sync` (`forgegod/mctechnology17-zmk-peripheral-status-sync` @ `fc84b4a4b806cb0b7ddb7b9d01f69e82708aece1`, all sync fields default `n`). DE keymaps include `behaviors/unicode.dtsi` and bind `&uc` aliases. A module-pin change edits only the target remote and revision. It does not rewrite keymap bindings or `default-mode`.

West checks out `zmkee/keebart-display-presets` as data at `keebart-display-presets/`. Keep its full SHA in sync with community `pairedPresets` in `boards/shields/sharp_mip/presets.json`. Review per-folder licenses on every update.

## Work Guidance

Keep the west project name `zmk-unicode` and the forgegod fork pin at a full commit SHA, not a floating branch.

## Verification

Record structure: `node scripts/check-product-records.mjs`. Firmware builds: `.github/workflows/build.yml`.

## Child DOX Index

None.
