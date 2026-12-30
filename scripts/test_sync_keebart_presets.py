"""Offline CLI tests for the community preset audit.

SPDX-License-Identifier: MIT
"""

import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


SCRIPT = Path(__file__).with_name("sync_keebart_presets.py")
SHARP = "sharp_mip_68x160"
OLED = "oled_64x128"


class PresetAuditTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.repo = Path(temp.name)
        self.community = self.repo / "presets/community"
        self.community.mkdir(parents=True)

    def preset(self, name, displays=(SHARP,), source="// Animation: balanced\n"):
        folder = self.community / name
        folder.mkdir()
        (folder / "LICENSE").write_text("MIT License\n", encoding="utf-8")
        metadata = {
            "schema": 2, "id": name, "name": name.title(),
            "tagline": "Snow", "description": "Winter display",
            "author": {"name": "Ada", "github": "https://github.com/ada"},
            "displays": {},
        }
        for display in displays:
            if display == SHARP:
                entry, board = "sharp_mip/preset.c", "sofle_bt"
            else:
                entry, board = "oled/preset.c", "sofle"
            (folder / entry).parent.mkdir()
            (folder / entry).write_text(source if display == SHARP else "#error OLED\n",
                                        encoding="utf-8")
            metadata["displays"][display] = {"entry": entry, "boards": [board]}
        (folder / "preset.json").write_text(json.dumps(metadata), encoding="utf-8")
        return folder

    def cli(self, *args, error=None):
        result = subprocess.run(
            [sys.executable, SCRIPT, "--presets-repo", self.repo, *args],
            text=True, capture_output=True,
        )
        if error is None:
            self.assertEqual(result.returncode, 0, result.stderr)
        else:
            self.assertNotEqual(result.returncode, 0)
            self.assertIn(error, result.stderr)
            self.assertNotIn("Traceback", result.stderr)
            self.assertEqual(result.stdout, "")
        return result.stdout

    def test_order_and_display_availability(self):
        (self.community / "README.md").touch()
        self.preset("winter", (OLED,))
        self.preset("ice", (SHARP, OLED))
        self.preset("snow_day")
        output = self.cli("--emit-json")
        self.assertEqual(output, self.cli("--emit-json"))
        dual, sharp, oled = json.loads(output)["pairedPresets"]
        self.assertEqual([dual["id"], sharp["id"], oled["id"]], ["ice", "snow_day", "winter"])
        self.assertEqual(sharp["kconfigSymbol"], "CONFIG_SHARP_MIP_KEEBART_PRESET_SNOW_DAY")
        self.assertEqual(dual["author"]["name"], "Ada")
        self.assertEqual(dual["tagline"], "Snow")
        mip = {"supported": True, "entry": "sharp_mip/preset.c", "boards": ["sofle_bt"]}
        wired = {"supported": True, "entry": "oled/preset.c", "boards": ["sofle"]}
        absent = {"supported": False, "entry": None, "boards": []}
        self.assertEqual(dual["displays"], {SHARP: mip, OLED: wired})
        self.assertEqual(sharp["displays"], {SHARP: mip, OLED: absent})
        self.assertEqual(oled["displays"], {SHARP: absent, OLED: wired})

    def test_animation_only_on_first_line(self):
        for mode in ("events", "balanced", "always"):
            self.preset(mode, source=f"// Animation: {mode}\n")
        self.preset("missing", source="/* header */\n// Animation: always\n")
        self.preset("unknown", source="// Animation: turbo\n")
        records = json.loads(self.cli("--emit-json"))["pairedPresets"]
        self.assertEqual({p["id"]: p["animationMode"] for p in records}, {
            "events": "events", "balanced": "balanced", "always": "always",
            "missing": "events", "unknown": "events",
        })

    def test_invalid_metadata(self):
        path = self.preset("sample") / "preset.json"
        original = json.loads(path.read_text())
        for field, value in (
            ("schema", 1), ("id", "other"), ("name", ""), ("tagline", None),
            ("description", 42), ("author", {"name": "Ada"}), ("author", {"github": "ada"}),
            ("displays", {}), ("displays", {SHARP: {"boards": ["sofle"]}}),
            ("displays", {SHARP: {"entry": "sharp_mip/preset.c", "boards": "sofle"}}),
        ):
            with self.subTest(field=field, value=value):
                path.write_text(json.dumps({**original, field: value}))
                self.cli("--emit-json", error=field)
        path.write_text("{")
        self.cli("--emit-json", error="preset.json")

    def test_license_required_even_for_oled_only(self):
        self.preset("alpha")
        path = self.preset("winter", (OLED,)) / "LICENSE"
        path.unlink()
        self.cli("--emit-json", error="winter/LICENSE")
        path.write_text(" \n\t")
        self.cli("--emit-json", error="LICENSE")

    def test_license_must_belong_to_the_preset(self):
        other = self.preset("alpha") / "LICENSE"
        path = self.preset("beta") / "LICENSE"
        path.unlink()
        path.symlink_to(other)
        self.cli("--emit-json", error="beta/LICENSE")

    def test_license_and_attribution_evidence(self):
        folder = self.preset("art")
        (folder / "CREDITS.md").touch()
        (folder / "licenses").mkdir()
        for filename in ("Z.txt", "A.txt"):
            (folder / "licenses" / filename).touch()
        (self.preset("other") / "LICENSE").write_text(
            "Copyright 2026\nSPDX-License-Identifier: Apache-2.0\n"
        )
        art, other = json.loads(self.cli("--emit-json"))["pairedPresets"]
        self.assertEqual(art["license"]["code"], "MIT")
        self.assertEqual(art["license"]["attributions"], [
            "CREDITS.md", "licenses/A.txt", "licenses/Z.txt",
        ])
        self.assertEqual(other["license"]["code"], "Apache-2.0")
        self.assertEqual(other["license"]["attributions"], [])

    def test_manifest_check_is_read_only(self):
        self.preset("ice", (SHARP, OLED))
        manifest = self.repo / "presets.json"
        data = json.loads(self.cli("--emit-json"))
        record = data["pairedPresets"][0]
        record["implemented"] = True
        record["license"]["cleared"] = True
        record["displays"][OLED]["metadataOnly"] = True
        data["pairedPresets"].insert(0, {"id": "keebart_horizon", "sourceFork": "Keebart/zmk-config"})
        original = json.dumps(data)
        manifest.write_text(original)
        self.cli("--check", "--manifest", manifest)
        self.assertEqual(manifest.read_text(), original)

        record["displays"][OLED]["boards"] = []
        changed = json.dumps(data)
        manifest.write_text(changed)
        self.cli("--check", "--manifest", manifest, error="ice")
        self.assertEqual(manifest.read_text(), changed)

    def test_manifest_rejects_missing_duplicate_and_stale_entries(self):
        self.preset("snow")
        record = json.loads(self.cli("--emit-json"))["pairedPresets"][0]
        manifest = self.repo / "presets.json"
        for entries, error in (
            ([], "snow"), ([record, record], "duplicate"),
            ([record, {**record, "id": "old"}], "old"),
            ([{**record, "license": {"code": "Other"}}], "license"),
        ):
            with self.subTest(error=error):
                manifest.write_text(json.dumps({"pairedPresets": entries}))
                self.cli("--check", "--manifest", manifest, error=error)

    def test_oled_only_needs_no_compiler_or_sdk(self):
        self.preset("wired", (OLED,))
        self.cli("--check-ram")

    @unittest.skipUnless(shutil.which("cc") and shutil.which("size"), "requires cc and size")
    def test_ram_counts_data_and_bss_per_sharp_preset(self):
        sdk = self.repo / "sdk headers"
        sdk.mkdir()
        (sdk / "mip_preset.h").write_text('#include "mip_canvas.h"\n')
        (sdk / "mip_canvas.h").write_text("#define BYTES 1024\n")
        source = (
            '#include "mip_preset.h"\n'
            'static volatile unsigned char state[BYTES];\n'
            'static volatile unsigned char pixels[BYTES] = {1};\n'
            'const unsigned char art[4096] = {1};\n'
            'int read_state(void) { return state[0] + pixels[0]; }\n'
        )
        self.preset("first", (SHARP, OLED), source)
        path = self.preset("second", source=source) / "sharp_mip/preset.c"
        args = ("--check-ram", "--sdk-dir", sdk)
        self.cli(*args)
        path.write_text(source + "unsigned char extra;\n")
        self.cli(*args, error="2048")
        path.write_text("static volatile char excess[4096];\nint read_buf(void) { return excess[0]; }")
        self.cli(*args, error="4096")
        path.write_text("#error broken_preset\n")
        self.cli(*args, error="broken_preset")
        self.cli("--check")
        self.assertFalse(list(self.repo.rglob("*.o")))


if __name__ == "__main__":
    unittest.main()
