#!/usr/bin/env python3
"""Audit a local zmkee/keebart-display-presets checkout without changing it.

SPDX-License-Identifier: MIT
"""

import argparse
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path


SHARP = "sharp_mip_68x160"
OLED = "oled_64x128"
SOURCE = "zmkee/keebart-display-presets"
RAM_LIMIT = 2048


def read_json(path):
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except ValueError as exc:
        raise ValueError(f"{path}: {exc}") from exc
    if not isinstance(data, dict):
        raise ValueError(f"{path}: expected a JSON object")
    return data


def nonblank(value):
    return isinstance(value, str) and bool(value.strip())


def checked_path(parent, path):
    if path.is_symlink() or parent.resolve() not in path.resolve().parents:
        raise ValueError(f"{path}: symlink or path outside {parent}")
    return path


def preset_file(folder, relative):
    path = checked_path(folder, folder / relative)
    if not path.is_file():
        raise ValueError(f"{path}: expected a file within the preset folder")
    return path


def read_displays(folder, displays):
    if not isinstance(displays, dict) or not displays.keys() & {SHARP, OLED}:
        raise ValueError(f"displays must include {SHARP} or {OLED}")

    result = {}
    for key in (SHARP, OLED):
        if key not in displays:
            result[key] = {"supported": False, "entry": None, "boards": []}
            continue
        spec = displays[key]
        if not isinstance(spec, dict):
            raise ValueError(f"displays.{key} must be an object")
        entry = spec.get("entry")
        boards = spec.get("boards")
        if not nonblank(entry) or Path(entry).is_absolute() or ".." in Path(entry).parts:
            raise ValueError(f"displays.{key}.entry must be a preset-relative path")
        if key == SHARP and entry != "sharp_mip/preset.c":
            raise ValueError(f"displays.{key}.entry must be sharp_mip/preset.c")
        preset_file(folder, entry)
        if not isinstance(boards, list) or not boards or not all(map(nonblank, boards)):
            raise ValueError(f"displays.{key}.boards must list board names")
        result[key] = {"supported": True, "entry": entry, "boards": boards}
    return result


def license_evidence(folder):
    text = preset_file(folder, "LICENSE").read_text(encoding="utf-8-sig").strip()
    if not text:
        raise ValueError("empty LICENSE")
    spdx = re.search(r"SPDX-License-Identifier:([^\r\n]*)", text)
    if spdx:
        code = spdx.group(1).partition("*/")[0].strip()
        if not code:
            raise ValueError("empty SPDX-License-Identifier in LICENSE")
    elif re.match(r"(?:The )?MIT License\b", text, re.IGNORECASE):
        code = "MIT"
    elif re.match(r"Apache License\s+Version 2\.0\b", text, re.IGNORECASE):
        code = "Apache-2.0"
    else:
        code = "UNKNOWN"

    credits = checked_path(folder, folder / "CREDITS.md")
    licenses = checked_path(folder, folder / "licenses")
    evidence = [credits]
    if licenses.exists():
        evidence.extend(checked_path(folder, p) for p in sorted(licenses.iterdir()))
    return {
        "code": code,
        "attributions": [p.relative_to(folder).as_posix() for p in evidence if p.is_file()],
    }


def read_preset(folder):
    data = read_json(preset_file(folder, "preset.json"))
    if data.get("schema") != 2:
        raise ValueError("preset.json requires schema 2")
    if data.get("id") != folder.name or not re.fullmatch(r"[a-zA-Z0-9_]+", folder.name):
        raise ValueError("id must match the folder and contain only letters, digits and _")
    for field in ("name", "tagline", "description"):
        if not nonblank(data.get(field)):
            raise ValueError(f"missing or blank {field}")
    author = data.get("author")
    for field in ("name", "github"):
        if not isinstance(author, dict) or not nonblank(author.get(field)):
            raise ValueError(f"missing or blank author.{field}")

    displays = read_displays(folder, data.get("displays"))
    sharp = displays[SHARP]
    mode = "events"
    if sharp["supported"]:
        with (folder / sharp["entry"]).open(encoding="utf-8") as source:
            match = re.fullmatch(r"//\s*Animation:\s*(events|balanced|always)\s*", source.readline())
        if match:
            mode = match.group(1)

    return {
        "id": folder.name,
        "name": data["name"],
        "tagline": data["tagline"],
        "description": data["description"],
        "author": author,
        "sourceFork": SOURCE,
        "animationMode": mode,
        "kconfigSymbol": "CONFIG_SHARP_MIP_KEEBART_PRESET_" + folder.name.upper(),
        "boards": sharp["boards"],
        "displays": displays,
        "license": license_evidence(folder),
    }


def audit(repo):
    community = (repo / "presets/community").resolve(strict=True)
    if repo.resolve() not in community.parents:
        raise ValueError(f"presets/community resolves outside the checkout: {community}")
    records = []
    symbols = {}
    for folder in sorted(community.iterdir()):
        checked_path(community, folder)
        if not folder.is_dir():
            continue
        try:
            record = read_preset(folder)
        except ValueError as exc:
            raise ValueError(f"{folder}: {exc}") from exc
        symbol = record["kconfigSymbol"]
        if symbol in symbols:
            raise ValueError(f"duplicate kconfigSymbol {symbol} for {symbols[symbol]} and {folder.name}")
        symbols[symbol] = folder.name
        records.append(record)
    if not records:
        raise ValueError(f"{repo}/presets/community: no community presets")
    return records


def check_fields(location, expected, actual):
    """Require source data while allowing extra integration fields at any depth."""
    if isinstance(expected, dict) and isinstance(actual, dict):
        for field, value in expected.items():
            if field not in actual:
                raise ValueError(f"{location}: missing {field}")
            check_fields(f"{location}.{field}", value, actual[field])
    elif type(expected) is not type(actual) or expected != actual:
        raise ValueError(f"{location}: expected {expected!r}, found {actual!r}")


def attribution_paths(items):
    """The product manifest can cite evidence in prose instead of listing paths."""
    paths = []
    for item in items:
        if item.startswith("licenses/") or len(item.split()) == 1:
            paths.append(item)
            continue
        for word in item.split():
            ref = word.rstrip(".,;")
            if ref == "CREDITS.md" or ref.startswith("licenses/"):
                paths.append(ref)
    return sorted(paths)


def check_manifest(path, records):
    entries = read_json(path).get("pairedPresets")
    if not isinstance(entries, list):
        raise ValueError(f"{path}: expected a pairedPresets array")
    by_id = {}
    for entry in entries:
        if not isinstance(entry, dict) or not nonblank(entry.get("id")):
            raise ValueError(f"{path}: invalid pairedPresets entry")
        key = entry["id"]
        if key in by_id:
            raise ValueError(f"{path}: duplicate preset {key}")
        by_id[key] = entry

    for record in records:
        key = record["id"]
        actual = by_id.pop(key, None)
        if actual is None:
            raise ValueError(f"{path}: missing community preset {key}")
        license_info = actual.get("license")
        if isinstance(license_info, dict):
            items = license_info.get("attributions")
            if not isinstance(items, list) or not all(map(nonblank, items)):
                raise ValueError(f"{path}: {key} requires license.attributions as a list of strings")
            license_info = {**license_info, "attributions": attribution_paths(items)}
        check_fields(f"{path}: {key}", record, {**actual, "license": license_info})
    for key, entry in by_id.items():
        if entry.get("sourceFork") == SOURCE:
            raise ValueError(f"{path}: stale community preset {key}")


def check_ram(repo, sdk, records):
    flags = ["-std=c11", "-Os", "-ffreestanding", "-fno-common", "-fno-pic",
             "-fno-pie", "-Wall", "-Wextra"]
    if sdk:
        if not sdk.is_dir():
            raise ValueError(f"{sdk}: SDK directory not found")
        flags.extend(["-I", sdk])

    with tempfile.TemporaryDirectory() as temp:
        obj = Path(temp) / "preset.o"
        for record in records:
            sharp = record["displays"][SHARP]
            if not sharp["supported"]:
                continue
            source = repo / "presets/community" / record["id"] / sharp["entry"]
            subprocess.run(["cc", *flags, "-c", source.resolve(), "-o", obj], check=True)
            result = subprocess.run(["size", "-B", "-d", obj], check=True,
                                    stdout=subprocess.PIPE, text=True)
            lines = result.stdout.splitlines()
            if len(lines) != 2 or lines[0].split()[:3] != ["text", "data", "bss"]:
                raise ValueError(f"{source}: unexpected size output")
            data, bss = map(int, lines[1].split()[1:3])
            used = data + bss
            if used > RAM_LIMIT:
                raise ValueError(f"{source}: .data + .bss = {used} bytes exceeds {RAM_LIMIT}")


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--presets-repo", required=True, type=Path,
                        help="checkout containing presets/community")
    parser.add_argument("--manifest", type=Path,
                        help="compare source fields, code licenses and attribution paths "
                             "with this presets.json")
    parser.add_argument("--sdk-dir", type=Path,
                        help="include directory for mip_preset.h and mip_canvas.h with --check-ram")
    parser.add_argument("--check-ram", action="store_true",
                        help="compile trusted Sharp MiP sources with cc and use GNU-compatible "
                             "size -B -d (Berkeley format) to check "
                             f".data + .bss <= {RAM_LIMIT} bytes per preset")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true",
                      help="validate inputs and print a short summary (default)")
    mode.add_argument("--emit-json", action="store_true",
                      help="write pairedPresets JSON with preset-relative evidence paths to stdout")
    args = parser.parse_args()
    try:
        records = audit(args.presets_repo)
        if args.manifest:
            check_manifest(args.manifest, records)
        if args.check_ram:
            check_ram(args.presets_repo, args.sdk_dir, records)
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    if args.emit_json:
        print(json.dumps({"pairedPresets": records}, indent=2, sort_keys=True))
    else:
        print(f"Audited {len(records)} community presets.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
