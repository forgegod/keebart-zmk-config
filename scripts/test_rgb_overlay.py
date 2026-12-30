# SPDX-License-Identifier: MIT
"""Regression cases for the ZMK v0.3 GNU linker map check."""

import io
import unittest
from contextlib import redirect_stdout

from check_rgb_overlay import check_map


MAP = """\
FLASH            0x26000 0xc6000 xr
RAM              0x20000000 0x40000 xw
                0x10000 __event_subscriptions_start = .
                0x10010 zmk_event_sub_sharp_mip_rgb_control_overlayzmk_position_state_changed
                0x10018 zmk_event_sub_keymapzmk_sensor_event
                0x10020 zmk_event_sub_keymapzmk_position_state_changed
                0x10028 __event_subscriptions_end = .
                0x18446 _image_ram_size = (_image_ram_end - _image_ram_start)
                0x5a150 _flash_used = ((LOADADDR (.last_section) + SIZEOF (.last_section)) - __rom_region_start)
"""


class OverlayMapTest(unittest.TestCase):
    def test_position_order_and_headroom(self):
        # The keymap also subscribes to sensor events. Only position order matters.
        with redirect_stdout(io.StringIO()) as output:
            check_map(MAP.replace("0x10018", "0x10008"), "central")
        self.assertIn("442032 bytes free", output.getvalue())
        self.assertIn("162746 bytes free", output.getvalue())

    def test_bad_position_order_or_range(self):
        for addr in ("0x10024", "0x10020", "0x0fff8"):
            with self.subTest(addr=addr), self.assertRaises(ValueError):
                check_map(MAP.replace("0x10010", addr), "central")

    def test_missing_position_subscription(self):
        with self.assertRaises(KeyError):
            check_map(MAP.replace("keymapzmk_position_state_changed", "other"), "central")

    def test_peripheral(self):
        with self.assertRaises(ValueError):
            check_map(MAP, "peripheral")
        peripheral = "\n".join(line for line in MAP.splitlines() if "zmk_event_sub_" not in line)
        with redirect_stdout(io.StringIO()) as output:
            check_map(peripheral, "peripheral")
        self.assertIn("absent", output.getvalue())
