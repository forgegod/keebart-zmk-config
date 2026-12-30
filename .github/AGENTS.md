# Workflows

## Purpose

GitHub Actions for this user config.

## Ownership

`workflows/build.yml` and `workflows/records.yml`.

## Local Contracts

`build.yml` calls `zmkfirmware/zmk/.github/workflows/build-user-config.yml@v0.3`. That is the firmware gate. `records.yml` checks CAP/CHG structure only. Neither workflow is permission to dispatch a build, flash a keyboard, or push.

ZMK USB requires the central role on split keyboards. Keep `CONFIG_ZMK_USB=y` in `*_left_defconfig` and omit it from `*_right_defconfig`. The ZMK `v0.3` Studio snippet enables ZMK USB, so keep `snippet: studio-rpc-usb-uart` on all left-half entries in `build.yaml` and omit it from all right-half entries, including `settings_reset`. Explicitly keep `CONFIG_USB_DEVICE_STACK=y` in `*_right_defconfig` so peripherals can detect USB power, show the Sharp MIP charging icon, and suppress deep sleep while plugged in.

### Known Warnings

Recheck warnings from run `51018303121` when upgrading beyond ZMK `v0.3`.

| Upstream workflow action | Deprecation warnings |
| --- | --- |
| `actions/checkout@v4` | Node.js 20 only |
| `actions/cache@v4`, `actions/upload-artifact@v4` | Node.js 20, `DEP0040` (`punycode`), `DEP0169` (`url.parse()`) |
| `actions/upload-artifact/merge@v4` | Node.js 20, `DEP0040` (`punycode`), `DEP0005` (`Buffer()`), `DEP0169` (`url.parse()`) |

- Upstream Zephyr `v3.5.0+zmk-fixes` deprecates `NRF_STORE_REBOOT_TYPE_GPREGRET`. Keep upstream reboot and retention settings to preserve nRF52840 UF2 entry via `&bootloader`.
- The same Zephyr release reports nRF52840 devicetree `unique_unit_address_if_enabled` warnings for `/soc/clock@40000000` and `/soc/power@40000000`, and for `/soc/acl@4001e000` and `/soc/flash-controller@4001e000`.
- Local board defconfigs produce harmless warnings with `settings_reset`. The shield disables BLE, so `ZMK_BLE_EXPERIMENTAL_CONN` cannot apply. Sofle reset builds also lack the display shield required for `SHARP_MIP_ROTATE_180`.

## Work Guidance

A unicode pin change is still built by the existing user-config workflow. Do not replace that workflow to vendor the unicode module.

## Verification

Run `node scripts/check-product-records.mjs` locally. Report the firmware workflow as unrun unless a GitHub run was actually observed.

For Sharp MiP RGB overlay jobs, check the West Build log for the listener order or peripheral exclusion and free FLASH and RAM bytes. The shield runs `scripts/check_rgb_overlay.py` before the reusable workflow packages the firmware.

## Child DOX Index

None.
