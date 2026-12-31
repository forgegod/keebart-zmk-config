"""Offline CLI tests for the community preset audit.

SPDX-License-Identifier: MIT
"""

import json
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


SCRIPT = Path(__file__).with_name("sync_keebart_presets.py")
SHARP = "sharp_mip_68x160"
OLED = "oled_64x128"


class RuntimeCycleCatalogTests(unittest.TestCase):
    def test_runtime_cycle_symbols_and_stable_ids(self):
        shield = SCRIPT.parents[1] / "boards/shields/sharp_mip"
        catalog = json.loads((shield / "presets.json").read_text())
        kconfig = (shield / "Kconfig.defconfig").read_text()
        symbols = set(re.findall(r"^config (\w+)$", kconfig, re.MULTILINE))
        self.assertIs(catalog["capability"]["runtimeCycleSubsets"], True)
        self.assertIs(catalog["capability"]["runtimeCycleOrder"], True)

        for key, symbol in {
            "centralRuntimeSwitch": "SHARP_MIP_CENTRAL_RUNTIME_SWITCH",
            "centralRuntimePersist": "SHARP_MIP_CENTRAL_RUNTIME_PERSIST",
            "centralRuntimeOrder": "SHARP_MIP_CENTRAL_RUNTIME_ORDER",
            "runtimeArtSwitch": "SHARP_MIP_RUNTIME_ART_SWITCH",
            "runtimeArtPersist": "SHARP_MIP_RUNTIME_ART_PERSIST",
            "runtimeArtOrder": "SHARP_MIP_RUNTIME_ART_ORDER",
        }.items():
            self.assertEqual(catalog["kconfig"][key], f"CONFIG_{symbol}")
            self.assertIn(symbol, symbols)

        central = {entry["id"]: entry for entry in catalog["centralStyles"]}
        self.assertEqual(central["default"]["label"], "Keebart Mod")
        self.assertEqual(central["default"]["kconfigSymbol"], "CONFIG_SHARP_MIP_CENTRAL_STYLE_DEFAULT")
        artwork = {entry["id"]: entry for entry in catalog["presets"]}
        self.assertNotIn("runtimeToken", artwork["random_boot_balloon_mountain"])
        self.assertNotIn("runtimeToken", artwork["central_bongo_cat"])

        central_tokens = ["default", "strata", "compact", "wpm_gauge", "battery_minimal", "bold_type"]
        self.assertEqual(
            set(central_tokens), {key for key, value in central.items() if "runtimeToken" in value}
        )
        for cycle_id, token in enumerate(central_tokens):
            entry = central[token]
            symbol = f"SHARP_MIP_CENTRAL_RUNTIME_INCLUDE_{token.upper()}"
            self.assertEqual(entry["runtimeCycleId"], cycle_id)
            self.assertEqual(entry["runtimeToken"], token)
            self.assertEqual(entry["runtimeIncludeSymbol"], f"CONFIG_{symbol}")
            self.assertIn(symbol, symbols)

        for cycle_id, (preset, token, suffix) in enumerate((
            ("static_balloon", "balloon", "INCLUDE_BALLOON"),
            ("static_mountain", "mountain", "INCLUDE_MOUNTAIN"),
            ("anim_urchin_loop", "urchin_loop", "ANIM"),
        )):
            entry = artwork[preset]
            symbol = f"SHARP_MIP_RUNTIME_ART_{suffix}"
            self.assertEqual(entry["runtimeCycleId"], cycle_id)
            self.assertEqual(entry["runtimeToken"], token)
            self.assertEqual(entry["runtimeIncludeSymbol"], f"CONFIG_{symbol}")
            self.assertIn(symbol, symbols)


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

    def test_community_must_resolve_inside_checkout(self):
        self.preset("snow")
        with tempfile.TemporaryDirectory() as external:
            target = Path(external) / "community"
            self.community.rename(target)
            self.community.symlink_to(target, target_is_directory=True)
            self.cli("--emit-json", error="community")

    def test_symlinked_preset_directory_is_rejected(self):
        folder = self.preset("snow")
        target = self.repo / "snow"
        folder.rename(target)
        folder.symlink_to(target, target_is_directory=True)
        self.cli("--emit-json", error="symlink")

    def test_duplicate_kconfig_symbol_is_rejected(self):
        self.preset("snow")
        if (self.community / "SNOW").exists():
            self.skipTest("requires a case-sensitive filesystem")
        self.preset("SNOW")
        self.cli("--emit-json", error="CONFIG_SHARP_MIP_KEEBART_PRESET_SNOW")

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

    def test_symlinked_attribution_evidence_is_rejected(self):
        folder = self.preset("art")
        external = self.repo / "external"
        external.mkdir()
        (external / "A.txt").touch()
        for name, target in (
            ("CREDITS.md", external / "A.txt"),
            ("licenses", external),
            ("licenses/A.txt", external / "A.txt"),
            ("licenses/B.txt", folder / "LICENSE"),
            ("licenses/missing.txt", external / "missing.txt"),
        ):
            with self.subTest(name=name):
                link = folder / name
                link.parent.mkdir(exist_ok=True)
                link.symlink_to(target, target_is_directory=target.is_dir())
                try:
                    self.cli("--emit-json", error=name)
                finally:
                    link.unlink()

    def test_empty_spdx_identifier_is_rejected(self):
        path = self.preset("art") / "LICENSE"
        for text in ("SPDX-License-Identifier:", "/* SPDX-License-Identifier:   */",
                     "SPDX-License-Identifier: \t\nMIT License\n"):
            with self.subTest(text=text):
                path.write_text(text)
                self.cli("--emit-json", error="SPDX")

    def test_unrecognized_license_is_unknown(self):
        path = self.preset("art") / "LICENSE"
        path.write_text("Copyright 2026 Ada\nCustom terms.\n")
        record = json.loads(self.cli("--emit-json"))["pairedPresets"][0]
        self.assertEqual(record["license"]["code"], "UNKNOWN")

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

    def test_manifest_requires_current_attribution_paths(self):
        folder = self.preset("art")
        (folder / "CREDITS.md").touch()
        (folder / "licenses").mkdir()
        (folder / "licenses/icons.txt").touch()
        manifest = self.repo / "presets.json"
        data = json.loads(self.cli("--emit-json"))
        license_info = data["pairedPresets"][0]["license"]
        license_info.update(cleared=True, artwork="See credits")
        manifest.write_text(json.dumps(data))
        self.cli("--check", "--manifest", manifest)
        del license_info["attributions"]
        manifest.write_text(json.dumps(data))
        self.cli("--check", "--manifest", manifest, error="attributions")
        for paths in (
            [], ["CREDITS.md"], ["CREDITS.md", "licenses/old.txt"],
            ["CREDITS.md.old", "licenses/icons.txt"],
            ["CREDITS.md", "licenses/icons.txt", "licenses/stale.txt"],
        ):
            with self.subTest(paths=paths):
                license_info["attributions"] = paths
                manifest.write_text(json.dumps(data))
                self.cli("--check", "--manifest", manifest, error="attributions")

    def test_manifest_checks_paths_cited_in_attribution_text(self):
        folder = self.preset("art")
        (folder / "CREDITS.md").touch()
        (folder / "licenses").mkdir()
        for name in ("a.txt", "b.txt"):
            (folder / "licenses" / name).touch()
        manifest = self.repo / "presets.json"
        data = json.loads(self.cli("--emit-json"))
        data["pairedPresets"][0]["license"]["attributions"] = [
            "Copyright 2026 Ada", "See CREDITS.md.",
            "Icons. See licenses/b.txt and licenses/a.txt.",
        ]
        manifest.write_text(json.dumps(data))
        self.cli("--check", "--manifest", manifest)
        (folder / "licenses/b.txt").unlink()
        self.cli("--check", "--manifest", manifest, error="attributions")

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

    def require_ram_tools(self):
        # Probe a known-good object separately so a broken preset still fails the test.
        with tempfile.TemporaryDirectory() as temp:
            obj = Path(temp) / "probe.o"
            try:
                subprocess.run(
                    ["cc", "-std=c11", "-Os", "-ffreestanding", "-fno-common", "-fno-pic",
                     "-fno-pie", "-Wall", "-Wextra", "-x", "c", "-c", "-", "-o", obj],
                    input=b"int probe;\n", capture_output=True, check=True,
                )
                result = subprocess.run(["size", "-B", "-d", obj], check=True,
                                        capture_output=True, text=True)
            except (OSError, subprocess.CalledProcessError) as exc:
                self.skipTest(f"requires compatible cc and size -B -d: {exc}")
            lines = result.stdout.splitlines()
            if len(lines) != 2 or lines[0].split()[:3] != ["text", "data", "bss"]:
                self.skipTest("requires Berkeley-format size output")

    def test_ram_counts_data_and_bss_per_sharp_preset(self):
        self.require_ram_tools()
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
