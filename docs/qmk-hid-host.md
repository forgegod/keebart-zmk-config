# Sharp MIP host telemetry over USB

The Sharp MIP add-on receives time, volume, input layout, weather, and media from
[`forgegod/zzeneg-qmk-hid-host`](https://github.com/forgegod/zzeneg-qmk-hid-host/tree/fceaea1c81887fcb869662c7a62b065083166273).
Connect the keyboard's central half (or standalone keyboard) to the host with a
USB data cable. Telemetry uses a vendor HID interface over USB. BLE keyboard
input can coexist with it. The BLE HID service cannot carry these reports.

## Firmware and display

Enable telemetry in the central build's `.conf`. Choose the fields to show.
All telemetry options default to off.

```ini
CONFIG_ZMK_USB=y
CONFIG_ZMK_DISPLAY=y
CONFIG_SHARP_MIP_WIDGET_STATUS=y
CONFIG_SHARP_MIP_CENTRAL_RAW_HID=y
CONFIG_USB_HID_DEVICE_COUNT=2
CONFIG_HID_INTERRUPT_EP_MPS=32

CONFIG_SHARP_MIP_CENTRAL_RAW_HID_TIME=y
CONFIG_SHARP_MIP_CENTRAL_RAW_HID_VOLUME=y
CONFIG_SHARP_MIP_CENTRAL_RAW_HID_LAYOUT=y
CONFIG_SHARP_MIP_CENTRAL_RAW_HID_LAYOUTS="EN,DE"
CONFIG_SHARP_MIP_CENTRAL_RAW_HID_WEATHER=y
CONFIG_SHARP_MIP_CENTRAL_RAW_HID_MEDIA=y
```

ZMK v0.3.0 enables Zephyr 3.5's `USB_DEVICE_HID` through `CONFIG_ZMK_USB`. The
keyboard uses `HID_0` and telemetry reserves `HID_1`. Set
`CONFIG_USB_HID_DEVICE_COUNT=2` and use an interrupt endpoint size of at least
32 bytes. Keep `CONFIG_USB_DEVICE_INITIALIZE_AT_BOOT=n` so ZMK enables USB
after telemetry registers its descriptor. The normal control endpoint handles
output reports via `SET_REPORT`. Leave `CONFIG_ENABLE_HID_INT_OUT_EP=n` for the
standard ZMK keyboard and lock indicator configuration.

With Studio, retain `CONFIG_ZMK_STUDIO=y` and the existing
`studio-rpc-usb-uart` snippet. That snippet uses CDC ACM. The required HID
device count is still **2** with Studio, and both HID instances and CDC ACM
need endpoints on the controller. These settings apply to the build that opts
in. Default builds compile out the add-on and keep the standard USB and BLE
descriptors.

The Default and Compact central styles reserve a `68×22` px upright slot (two
8 px UNSCII rows at `y=2` and `y=12`, rotated `±90°` onto the landscape-addressed
Sharp MiP panel to match `CONFIG_SHARP_MIP_ROTATE_180`). On the LVGL display
queue, keep a zero-initialized `struct sharp_mip_raw_hid_status` alive through
`LV_EVENT_DELETE`, call `sharp_mip_raw_hid_status_init(&widget, parent)`, and
position `sharp_mip_raw_hid_status_obj(&widget)` inside the style's add-on band.
Row 1 packs time and layout (`HH:MM DE`, or `--:--` when disconnected). Row 2
prioritizes volume and weather (`80% 21C`, dropping `C` to `100% -10` when
needed to preserve digits within 8 columns; or `Vol 80%` / `21 C` alone), and
falls back to media (`title`, `compact_media`, or `artist`; playback status is
omitted in the compact 2-row slot) only when neither volume nor weather is
active.

The widget draws into a static `68×22` LVGL 8 canvas buffer (`1,496` B in BSS)
and uses `CONFIG_LV_Z_MEM_POOL_SIZE=8192` via `Kconfig.defconfig`. On a
dedicated display queue, check the high-water mark with all intended fields and
widgets active, and increase `CONFIG_ZMK_DISPLAY_DEDICATED_THREAD_STACK_SIZE`
by 512 bytes if the existing build has little headroom.

The host normally sends time once per minute even when its row is disabled.
After 125 seconds without a valid report, or when USB disconnects, the widget
shows `--:--` if time is enabled and clears its slot otherwise. Change-only fields
reappear when the host sends fresh values.

## Host configuration

This is the companion app's distributed `qmk-hid-host.json` template.

```json
{
  "devices": [
    {
      "name": "stront",
      "productId": "0x0844"
    }
  ],
  "layouts": ["en"]
}
```

1. Run `qmk-hid-host -p` with the keyboard connected. Use the keyboard's
   `PID` for `productId` and keep the `0x` prefix. Save its `VID` and `PID` for
   Linux permissions. The app matches PID, usage page `0xFF60`, and usage
   `0x61`. The VID is used for the Linux rule.
2. Enter the OS input source names in `layouts` in the same order as the
   firmware's comma-separated display labels. For example, `["en", "de"]`
   maps to `"EN,DE"`. The firmware trims labels, limits them to eight printable
   ASCII characters and uses `L<n>` for a missing or empty entry.
3. Start `qmk-hid-host -c ./qmk-hid-host.json`. On Linux and macOS, weather
   also requires `curl` and a `weather` object such as
   `"weather": {"url": "https://wttr.in/Hamburg?format=%t"}`. On Linux, the
   companion's `"extendedMedia": true` option enables the extended media
   report. Media metadata comes from MPRIS over D-Bus.

### Linux

For a systemd desktop session, create
`/etc/udev/rules.d/70-qmk-hid-host.rules` with the following rule and substitute
your actual four-digit VID and PID.

```udev
SUBSYSTEM=="hidraw", KERNEL=="hidraw*", ATTRS{idVendor}=="feed", ATTRS{idProduct}=="0844", TAG+="uaccess"
```

Run `sudo udevadm control --reload-rules`, then unplug and reconnect the
keyboard. On systems without an active local seat, use a dedicated group with
group read/write on the matching `hidraw` node.

### macOS and Windows

On macOS, provide a config path with `-c` and use the exact names reported by
the layout provider for your input sources. Media support uses Spotify.
On Windows, run `qmk-hid-host.exe -c qmk-hid-host.json` in a terminal to verify
the device and config before switching to the silent executable for Startup.
Close VIA or Vial if either has claimed the vendor interface. The Windows host
build supplies time, volume, layout and media.

## Wire format and privacy

HIDAPI takes a leading zero for the unnumbered report and 32 payload bytes,
zero-padded by the host. The offsets below are relative to the payload's
opcode byte at offset 0.

| Opcode | Payload after opcode |
| --- | --- |
| `0xAA` | `u8` hour (0–23), `u8` minute (0–59) |
| `0xAB` | `u8` volume percent (0–100) |
| `0xAC` | `u8` index into the configured layout list |
| `0xAD` | `u8` byte length (0–30), then artist bytes |
| `0xAE` | `u8` byte length (0–30), then title bytes on Linux and Windows. On macOS, eight space-padded Spotify text bytes start immediately after the opcode |
| `0xAF` | Signed `i8` temperature in Celsius |
| `0xB0` | Eight space-padded compact media bytes |
| `0xB1` | `u16 LE` duration in seconds, `u16 LE` position in seconds, `u8` playback status (0 stopped, 1 playing, 2 paused), `u8` artist length (0–21), then artist bytes |

For `0xAE`, the decoder recognizes the fixed-width macOS form by its initial
text byte and zero padding after the eighth byte. All strings are filtered to
ASCII `0x20`–`0x7E` before reaching LVGL. Reports are untrusted host input.
The firmware validates framing, lengths and numeric ranges, keeps the values
in RAM for display, and ignores relay opcodes. Do not send sensitive data in
these reports. The USB interface carries the values in plaintext and media
metadata can be visible on the display.

The firmware transport, decoder, and widget are original MIT code based on
the companion's MIT wire format and ZMK/Zephyr APIs. The widget uses LVGL's
bundled UNSCII_8 font and does not use external artwork.
