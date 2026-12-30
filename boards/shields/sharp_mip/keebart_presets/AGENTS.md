# Sharp MiP preset imports

## Purpose

Provide the Keebart Sharp MiP drawing ABI and Horizon design.

## Ownership

Only `mip_preset.h`, `mip_canvas.h` and `presets/keebart_horizon/preset.c` are vendored here.

## Local Contracts

Use the MIT `Keebart/zmk-config` sources under `boards/shields/sharp_mip/display/` at the Horizon revision in `../presets.json`. Community code stays in the West checkout. Exclude the contest repository's SDK, tools and official sources.

## Work Guidance

Verify the root license before updating. Preserve upstream file bytes and update `THIRD_PARTY_NOTICES.md` and the Horizon pin together.

## Verification

Compare all three Git blobs with upstream. From this directory run `cc -std=c11 -Wall -Wextra -fsyntax-only -I . mip_preset.h mip_canvas.h presets/keebart_horizon/preset.c`.

## Child DOX Index

None.
