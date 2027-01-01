# Spatial RGB

## Purpose

Provide opt-in underglow and split-board geometry through the ZMK v0.3 API.

## Ownership

The MIT effect renderer, LED geometry, slot and label helpers, and ZMK underglow adapter.

## Local Contracts

Keep runtime slots in the range 0–3. Store the slot index in the stock `rgb/underglow/state` settings record. Apply the 0–44 effect mapping at render and label lookup time.

Use board coordinates and LED chain order. Compact Corne and Piantor chains omit the three outer-column LEDs. Resolve reactive presses to full-layout coordinates and accept only originating-half presses.

Keep effect labels short enough for eight 8-pixel glyphs in the Sharp MiP overlay. Update the published preset catalog when an effect label, ID, or reactive flag changes.

LED frame work snapshots state and reactive hits under `rgb_lock`. Render pixels and write the LED strip after releasing that lock. Maintain a minimum 1,024-byte low-priority worker stack for spatial RGB. The reported on preference drives keymap toggles. Idle and USB conditions govern physical output.

## Work Guidance

Keep the effect code and helpers buildable on the host. Preserve MIT copyright notices. Use the existing ZMK behavior for split control messages. Reduce time phases before converting to float and bound inputs to trigonometric functions.

## Verification

Run `python3 scripts/test_spatial_rgb.py` and the spatial RGB smoke pair in `build.yaml`. When frame rendering or LED writes change, check the linked low-priority worker stack paths and account for a floating-point exception frame.

## Child DOX Index

None.
