"""Compile the shared spatial RGB code and verify the published effect catalog."""

import json
from pathlib import Path
import re
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
RGB = ROOT / "src/rgb"


class SpatialRgbTests(unittest.TestCase):
    def test_geometry_and_catalog(self):
        presets = json.loads((ROOT / "boards/shields/sharp_mip/presets.json").read_text())
        spatial = presets["capability"]["keebart_spatial_rgb"]
        self.assertEqual(spatial["rgbSlots"], 4)
        self.assertEqual(spatial["kconfig"]["enable"], "CONFIG_KEEBART_SPATIAL_RGB")
        slots = [f"CONFIG_KEEBART_RGB_SLOT_{slot}" for slot in range(4)]
        self.assertEqual(spatial["kconfig"]["slots"], slots)
        self.assertEqual(spatial["defaultEffects"], [2, 6, 13, 14])

        kconfig = (ROOT / "Kconfig").read_text()
        for symbol, default in zip(slots, spatial["defaultEffects"]):
            self.assertRegex(
                kconfig,
                re.compile(
                    rf"^config {symbol.removeprefix('CONFIG_')}\n"
                    rf"    int [^\n]+\n    depends on KEEBART_SPATIAL_RGB\n"
                    rf"    range 0 44\n    default {default}$",
                    re.MULTILINE,
                ),
            )

        with tempfile.TemporaryDirectory() as temp:
            binary = Path(temp) / "spatial-rgb"
            for geometry in ("CORNE", "PIANTOR", "SOFLE"):
                with self.subTest(geometry=geometry):
                    subprocess.run(
                        ["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", str(RGB),
                         f"-DKEEBART_RGB_GEOMETRY_{geometry}",
                         *(f"-D{slot}={value}" for slot, value in zip(slots, (4, 29, 0, 14))),
                         str(ROOT / "tests/spatial_rgb_test.c"), str(RGB / "render.c"),
                         str(RGB / "slots.c"), "-lm", "-o", str(binary)],
                        check=True,
                    )
                    subprocess.run([binary], check=True)

            rows = subprocess.check_output([binary, "--catalog"], text=True).splitlines()
            catalog = [
                {"id": int(id_), "label": label, "reactive": reactive == "1"}
                for id_, label, reactive in (row.split("\t") for row in rows)
            ]
            self.assertEqual([effect["id"] for effect in catalog], list(range(45)))
            self.assertEqual(spatial["effects"], catalog)


if __name__ == "__main__":
    unittest.main(verbosity=2)
