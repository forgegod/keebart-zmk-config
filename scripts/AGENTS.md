# Record and display tools

## Purpose

Validate CAP and CHG structure, convert display art, audit presets and exercise display helpers on the host.

## Ownership

`check-product-records.mjs`, `convert_display_art.py`, `sync_keebart_presets.py`, `test_sync_keebart_presets.py`, `test_keebart_helpers.py`, `test_keebart_blit.c`, `check_rgb_overlay.py`, `test_rgb_overlay.py` and `test_spatial_rgb.py`.

## Local Contracts

The record validator checks record shape and evidence paths. For this repository it accepts `config/*.keymap` and `.github/workflows/build.yml` as evidence paths. Citing a path does not mean the firmware workflow ran.

The Sharp MiP post-build check reads the final GNU linker map. Compare the ZMK position subscriptions by address within the subscription table, reject a linked overlay on peripherals and report FLASH and RAM headroom. Keep the checker usable with the build image's Python standard library.

## Work Guidance

Cover a new evidence rule in `tests/records-evidence.test.mjs` with one accepted path and one rejected path.

Keep runtime cycle order and settings compatibility cases in the compiled `test_keebart_helpers.py` harness. Check the published runtime capability flags, stable IDs, tokens, and Kconfig names in `test_sync_keebart_presets.py`.

## Verification

Run `node scripts/check-product-records.mjs` and `node --test tests/records-evidence.test.mjs`.

Run the Sharp MiP and spatial RGB host tests from the repository root.

```sh
python3 scripts/test_keebart_helpers.py
python3 scripts/test_spatial_rgb.py
python3 -m unittest discover -s scripts -p 'test_sync_keebart_presets.py' -v
python3 -m unittest discover -s scripts -p 'test_rgb_overlay.py' -v
shield=boards/shields/sharp_mip
test_bin=$(mktemp)
cc -std=c11 -Wall -Wextra -Werror -I"$shield/keebart_presets" -I"$shield/widgets" scripts/test_keebart_blit.c -o "$test_bin" && "$test_bin"
rm -f "$test_bin"
```

## Child DOX Index

None.
