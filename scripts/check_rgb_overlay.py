#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Check ZMK v0.3 position listener order and report GNU ld region headroom."""

import argparse
import re
from pathlib import Path

OVERLAY = "zmk_event_sub_sharp_mip_rgb_control_overlayzmk_position_state_changed"
KEYMAP = "zmk_event_sub_keymapzmk_position_state_changed"


def check_map(link_map, role):
    # Compare addresses, ignoring archive member lists and discarded sections.
    symbols = re.findall(r"^[ \t]*(0x[0-9a-fA-F]+)[ \t]+(\w+)\b", link_map, re.M)
    addresses = {name: int(addr, 16) for addr, name in symbols}
    start = addresses["__event_subscriptions_start"]
    end = addresses["__event_subscriptions_end"]
    if role == "central":
        overlay, keymap = addresses[OVERLAY], addresses[KEYMAP]
        if not start <= overlay < keymap < end:
            raise ValueError(f"expected RGB overlay ({overlay:#x}) before keymap ({keymap:#x}) "
                             "inside .event_subscription")
        print(f"RGB overlay position listener {overlay:#x} precedes keymap {keymap:#x}")
    else:
        if OVERLAY in addresses or "sharp_mip_rgb_control_overlay_init" in addresses:
            raise ValueError("RGB overlay linked on peripheral")
        print("RGB overlay absent on peripheral")

    regions = dict(re.findall(r"^(FLASH|RAM)\s+0x\w+\s+(0x\w+)", link_map, re.M))
    for region, symbol in (("FLASH", "_flash_used"), ("RAM", "_image_ram_size")):
        size = int(regions[region], 16)
        used = addresses[symbol]
        print(f"{region}: {used}/{size} bytes used, {size - used} bytes free")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("map", type=Path)
    parser.add_argument("role", choices=("central", "peripheral"))
    args = parser.parse_args()
    try:
        check_map(args.map.read_text(), args.role)
    except (KeyError, ValueError) as error:
        parser.error(f"{args.map}: {error}")
