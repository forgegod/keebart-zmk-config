#!/usr/bin/env python3
"""Convert 68x140 portrait art into LVGL 8 indexed 1-bit C arrays for sharp_mip.

Output matches boards/shields/sharp_mip/widgets/art.c:
- Color format: LV_IMG_CF_INDEXED_1BIT
- Physical dimensions: 140x68 (rotated 90 deg CW from 68x140 portrait)
- Data size: 1232 bytes per frame (8-byte BGRA palette + 18 * 68 pixel bytes)
- Conditional palette under #if CONFIG_SHARP_MIP_WIDGET_INVERTED
- Conditional 180 deg rotated pixel buffer under #ifdef CONFIG_SHARP_MIP_ROTATE_180

Supports PNG inputs via Pillow when installed, with a pure-stdlib PNG reader
fallback (8-bit non-interlaced Grayscale, Grayscale+Alpha, RGB, RGBA) and
pure-stdlib PBM (P1/P4) support.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import binascii
import os
import re
import struct
import sys
import tempfile
import zlib
from dataclasses import dataclass
from pathlib import Path
from typing import List, Optional, Sequence, Tuple

PORTRAIT_W = 68
PORTRAIT_H = 140
PHYS_W = 140
PHYS_H = 68
ROW_STRIDE = (PHYS_W + 7) // 8  # 18 bytes
PALETTE_BYTES = 8  # Two 4-byte BGRA entries
PIXEL_BYTES = ROW_STRIDE * PHYS_H  # 1224 bytes
FRAME_DATA_SIZE = PALETTE_BYTES + PIXEL_BYTES  # 1232 bytes

_C_IDENT_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")

try:
    from PIL import Image as _PILImage  # type: ignore

    HAS_PIL = True
except ImportError:
    _PILImage = None
    HAS_PIL = False


@dataclass(frozen=True)
class GrayImage:
    """8-bit grayscale image (row-major, 0=black, 255=white)."""

    width: int
    height: int
    pixels: List[int]

    def get(self, x: int, y: int) -> int:
        return self.pixels[y * self.width + x]


@dataclass(frozen=True)
class ConvertedFrame:
    """Packed LVGL 8 1-bit frame matching boards/shields/sharp_mip/widgets/art.c."""

    label: str
    source: str
    normal_bytes: bytes
    rotated_bytes: bytes

    @property
    def data_size(self) -> int:
        return PALETTE_BYTES + len(self.normal_bytes)


def _validate_c_identifier(name: str) -> str:
    if not _C_IDENT_RE.match(name):
        raise ValueError(f"Invalid C identifier: {name!r}")
    return name


def _rgb_to_luma(r: int, g: int, b: int) -> int:
    return int(round(0.299 * r + 0.587 * g + 0.114 * b))


def _blend_on_white(val: int, alpha: int) -> int:
    return (val * alpha + 255 * (255 - alpha) + 127) // 255


def _paeth_predictor(a: int, b: int, c: int) -> int:
    p = a + b - c
    pa = abs(p - a)
    pb = abs(p - b)
    pc = abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    if pb <= pc:
        return b
    return c


def read_png_stdlib(data: bytes) -> GrayImage:
    """Decode 8-bit non-interlaced PNG (color types 0, 2, 4, 6) using stdlib only."""
    sig = b"\x89PNG\r\n\x1a\n"
    if not data.startswith(sig):
        raise ValueError("Not a valid PNG signature")

    pos = 8
    width = height = bit_depth = color_type = interlace = None
    idat_parts: List[bytes] = []

    while pos < len(data):
        if pos + 8 > len(data):
            raise ValueError("Truncated PNG chunk header")
        length, chunk_type = struct.unpack(">I4s", data[pos : pos + 8])
        pos += 8
        if pos + length + 4 > len(data):
            raise ValueError(f"Truncated PNG chunk {chunk_type!r}")
        chunk_data = data[pos : pos + length]
        pos += length + 4  # skip CRC

        if chunk_type == b"IHDR":
            if length != 13:
                raise ValueError("Invalid IHDR chunk length")
            width, height, bit_depth, color_type, comp, filt, interlace = struct.unpack(
                ">IIBBBBB", chunk_data
            )
            if comp != 0 or filt != 0:
                raise ValueError("Unsupported PNG compression or filter method")
        elif chunk_type == b"IDAT":
            idat_parts.append(chunk_data)
        elif chunk_type == b"IEND":
            break

    if width is None or height is None or bit_depth is None or color_type is None:
        raise ValueError("Missing IHDR chunk in PNG")
    if width <= 0 or height <= 0:
        raise ValueError(f"Invalid PNG dimensions: {width}x{height}")
    if width > 4096 or height > 4096:
        raise ValueError(f"PNG dimensions exceed safety cap (4096x4096): {width}x{height}")
    if bit_depth != 8:
        raise ValueError(
            f"Pure-stdlib PNG reader supports only 8-bit depth (got {bit_depth}-bit); install Pillow"
        )
    if interlace != 0:
        raise ValueError("Pure-stdlib PNG reader does not support interlaced PNGs; install Pillow")

    channels_map = {0: 1, 2: 3, 4: 2, 6: 4}
    if color_type not in channels_map:
        raise ValueError(
            f"Pure-stdlib PNG reader does not support color_type={color_type}; install Pillow"
        )
    bpp = channels_map[color_type]
    stride = width * bpp

    expected_len = height * (stride + 1)
    decomp = zlib.decompressobj()
    raw = decomp.decompress(b"".join(idat_parts), max_length=expected_len + 1)
    if decomp.unconsumed_tail or not decomp.eof or len(raw) != expected_len:
        raise ValueError(f"Unexpected decompressed PNG size: {len(raw)} != {expected_len}")

    decoded_rows: List[bytearray] = []
    prev_row = bytearray(stride)
    offset = 0
    for _ in range(height):
        ftype = raw[offset]
        offset += 1
        row = bytearray(raw[offset : offset + stride])
        offset += stride

        if ftype == 0:
            pass
        elif ftype == 1:  # Sub
            for i in range(bpp, stride):
                row[i] = (row[i] + row[i - bpp]) & 0xFF
        elif ftype == 2:  # Up
            for i in range(stride):
                row[i] = (row[i] + prev_row[i]) & 0xFF
        elif ftype == 3:  # Average
            for i in range(stride):
                left = row[i - bpp] if i >= bpp else 0
                up = prev_row[i]
                row[i] = (row[i] + ((left + up) >> 1)) & 0xFF
        elif ftype == 4:  # Paeth
            for i in range(stride):
                left = row[i - bpp] if i >= bpp else 0
                up = prev_row[i]
                up_left = prev_row[i - bpp] if i >= bpp else 0
                row[i] = (row[i] + _paeth_predictor(left, up, up_left)) & 0xFF
        else:
            raise ValueError(f"Unsupported PNG filter type: {ftype}")

        decoded_rows.append(row)
        prev_row = row

    pixels: List[int] = []
    for row in decoded_rows:
        if color_type == 0:  # Grayscale
            pixels.extend(row)
        elif color_type == 4:  # Grayscale + Alpha
            for i in range(0, stride, 2):
                pixels.append(_blend_on_white(row[i], row[i + 1]))
        elif color_type == 2:  # RGB
            for i in range(0, stride, 3):
                pixels.append(_rgb_to_luma(row[i], row[i + 1], row[i + 2]))
        elif color_type == 6:  # RGBA
            for i in range(0, stride, 4):
                r = _blend_on_white(row[i], row[i + 3])
                g = _blend_on_white(row[i + 1], row[i + 3])
                b = _blend_on_white(row[i + 2], row[i + 3])
                pixels.append(_rgb_to_luma(r, g, b))

    return GrayImage(width=width, height=height, pixels=pixels)


def write_png_stdlib(img: GrayImage) -> bytes:
    """Encode a GrayImage as an 8-bit non-interlaced grayscale PNG using stdlib only."""

    def chunk(ctype: bytes, payload: bytes) -> bytes:
        crc = binascii.crc32(ctype + payload) & 0xFFFFFFFF
        return struct.pack(">I4s", len(payload), ctype) + payload + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", img.width, img.height, 8, 0, 0, 0, 0)
    raw = bytearray()
    for y in range(img.height):
        raw.append(0)  # Filter None
        start = y * img.width
        raw.extend(img.pixels[start : start + img.width])
    idat = zlib.compress(bytes(raw), level=9)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b"")


def write_rgba_png_stdlib(width: int, height: int, rgba: bytes) -> bytes:
    """Encode raw RGBA bytes as an 8-bit non-interlaced RGBA PNG using stdlib only."""
    if len(rgba) != width * height * 4:
        raise ValueError("RGBA buffer length mismatch")

    def chunk(ctype: bytes, payload: bytes) -> bytes:
        crc = binascii.crc32(ctype + payload) & 0xFFFFFFFF
        return struct.pack(">I4s", len(payload), ctype) + payload + struct.pack(">I", crc)

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    stride = width * 4
    raw = bytearray()
    for y in range(height):
        raw.append(0)  # Filter None
        start = y * stride
        raw.extend(rgba[start : start + stride])
    idat = zlib.compress(bytes(raw), level=9)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", idat) + chunk(b"IEND", b"")


def _read_pbm_stdlib(data: bytes) -> GrayImage:
    """Decode Netpbm PBM (P1 ASCII or P4 binary). Note: PBM 1=black, 0=white."""
    idx = 0
    n = len(data)

    def next_token() -> bytes:
        nonlocal idx
        while idx < n:
            b = data[idx]
            if b in b" \t\r\n":
                idx += 1
            elif b == ord("#"):
                while idx < n and data[idx] != ord("\n"):
                    idx += 1
            else:
                break
        start = idx
        while idx < n and data[idx] not in b" \t\r\n#":
            idx += 1
        return data[start:idx]

    magic = next_token()
    if magic not in (b"P1", b"P4"):
        raise ValueError(f"Unsupported PBM magic: {magic!r}")
    width = int(next_token())
    height = int(next_token())
    if width <= 0 or height <= 0:
        raise ValueError(f"Invalid PBM dimensions: {width}x{height}")
    if width > 4096 or height > 4096:
        raise ValueError(f"PBM dimensions exceed safety cap (4096x4096): {width}x{height}")

    pixels: List[int] = []
    if magic == b"P1":
        while len(pixels) < width * height:
            tok = next_token()
            if not tok:
                raise ValueError("Unexpected EOF in ASCII PBM")
            for ch in tok:
                if ch == ord("0"):
                    pixels.append(255)  # PBM 0 = white
                elif ch == ord("1"):
                    pixels.append(0)  # PBM 1 = black
                else:
                    raise ValueError(f"Invalid P1 PBM digit: {chr(ch)!r}")
        pixels = pixels[: width * height]
    else:
        # Reject comments after height or skip exactly one whitespace byte before raster data.
        if idx < n and data[idx] == ord("#"):
            raise ValueError("Comments after height are not supported in binary P4 PBM")
        if idx < n and data[idx] in b" \t\r\n":
            idx += 1
        row_bytes = (width + 7) // 8
        expected = row_bytes * height
        raster = data[idx : idx + expected]
        if len(raster) < expected:
            raise ValueError("Unexpected EOF in binary PBM")
        for y in range(height):
            row_start = y * row_bytes
            for x in range(width):
                bit = (raster[row_start + (x // 8)] >> (7 - (x % 8))) & 1
                pixels.append(0 if bit else 255)

    return GrayImage(width=width, height=height, pixels=pixels)


def load_image(path: Path, use_pil: bool = True) -> GrayImage:
    """Load PNG (via Pillow if available, else stdlib) or PBM into a GrayImage."""
    suffix = path.suffix.lower()
    raw = path.read_bytes()

    if suffix == ".pbm" or raw.startswith((b"P1", b"P4")):
        return _read_pbm_stdlib(raw)

    if use_pil and HAS_PIL:
        assert _PILImage is not None
        with _PILImage.open(path) as img:
            w, h = img.size
            if w <= 0 or h <= 0:
                raise ValueError(f"Invalid image dimensions: {w}x{h}")
            if w > 4096 or h > 4096:
                raise ValueError(f"Image dimensions exceed safety cap (4096x4096): {w}x{h}")
            rgba = img.convert("RGBA")
            bg = _PILImage.new("RGBA", rgba.size, (255, 255, 255, 255))
            composited = _PILImage.alpha_composite(bg, rgba).convert("L")
            return GrayImage(
                width=composited.width,
                height=composited.height,
                pixels=list(composited.getdata()),
            )

    if raw.startswith(b"\x89PNG\r\n\x1a\n"):
        return read_png_stdlib(raw)

    raise RuntimeError(
        f"Cannot decode {path}: install Pillow for this format (stdlib fallback supports 8-bit PNG and PBM)"
    )


def resize_gray(img: GrayImage, target_w: int, target_h: int, use_pil: bool = True) -> GrayImage:
    """Resize GrayImage to (target_w, target_h)."""
    if img.width == target_w and img.height == target_h:
        return img

    if use_pil and HAS_PIL:
        assert _PILImage is not None
        pil_img = _PILImage.new("L", (img.width, img.height))
        pil_img.putdata(img.pixels)
        resized = pil_img.resize((target_w, target_h), _PILImage.Resampling.LANCZOS)
        return GrayImage(width=target_w, height=target_h, pixels=list(resized.getdata()))

    # Pure-stdlib nearest-neighbor fallback
    out: List[int] = []
    for y in range(target_h):
        sy = min(img.height - 1, (y * img.height) // target_h)
        row_off = sy * img.width
        for x in range(target_w):
            sx = min(img.width - 1, (x * img.width) // target_w)
            out.append(img.pixels[row_off + sx])
    return GrayImage(width=target_w, height=target_h, pixels=out)


def binarize_portrait(
    img: GrayImage,
    dither: str = "threshold",
    threshold: int = 128,
    invert: bool = False,
    use_pil: bool = True,
) -> List[List[int]]:
    """Convert 68x140 GrayImage into 68x140 [py][px] 1-bit grid (0=black, 1=white)."""
    if img.width != PORTRAIT_W or img.height != PORTRAIT_H:
        raise ValueError(
            f"Expected portrait {PORTRAIT_W}x{PORTRAIT_H}, got {img.width}x{img.height}"
        )

    if dither == "floyd-steinberg" and use_pil and HAS_PIL:
        assert _PILImage is not None
        pil_img = _PILImage.new("L", (img.width, img.height))
        pil_img.putdata(img.pixels)
        bw = pil_img.convert("1", dither=_PILImage.Dither.FLOYDSTEINBERG)
        flat = [1 if v else 0 for v in bw.getdata()]
    else:
        if dither == "floyd-steinberg" and not (use_pil and HAS_PIL):
            print(
                "warning: Pillow not available; falling back to threshold dithering",
                file=sys.stderr,
            )
        flat = [1 if v >= threshold else 0 for v in img.pixels]

    if invert:
        flat = [1 - b for b in flat]

    return [flat[py * PORTRAIT_W : (py + 1) * PORTRAIT_W] for py in range(PORTRAIT_H)]


def pack_physical_rows(grid_140x68: Sequence[Sequence[int]]) -> bytes:
    """Pack a 140x68 physical 1-bit grid MSB-first into 18 * 68 = 1224 bytes."""
    if len(grid_140x68) != PHYS_H or any(len(r) != PHYS_W for r in grid_140x68):
        raise ValueError(f"Expected physical grid {PHYS_W}x{PHYS_H}")

    out = bytearray(PIXEL_BYTES)
    for y in range(PHYS_H):
        row = grid_140x68[y]
        base = y * ROW_STRIDE
        for x in range(PHYS_W):
            if row[x]:
                out[base + (x // 8)] |= 1 << (7 - (x % 8))
    return bytes(out)


def unpack_physical_rows(data: bytes) -> List[List[int]]:
    """Unpack 1224 bytes back into a 140x68 [y][x] physical 1-bit grid."""
    if len(data) != PIXEL_BYTES:
        raise ValueError(f"Expected {PIXEL_BYTES} pixel bytes, got {len(data)}")

    grid: List[List[int]] = []
    for y in range(PHYS_H):
        base = y * ROW_STRIDE
        row = [(data[base + (x // 8)] >> (7 - (x % 8))) & 1 for x in range(PHYS_W)]
        grid.append(row)
    return grid


def portrait_to_frame(
    portrait: Sequence[Sequence[int]], label: str, source: str
) -> ConvertedFrame:
    """Rotate 68x140 portrait grid into normal (90 deg CW) and rotated-180 buffers.

    Matches boards/shields/sharp_mip/widgets/art.c:
    - Normal (#else):                      N[y][x] = P[139 - x][y]
    - Rotated (#ifdef CONFIG_SHARP_MIP_ROTATE_180): R[y][x] = N[67 - y][139 - x] = P[x][67 - y]
    """
    normal = [[portrait[PHYS_W - 1 - x][y] for x in range(PHYS_W)] for y in range(PHYS_H)]
    rotated = [[normal[PHYS_H - 1 - y][PHYS_W - 1 - x] for x in range(PHYS_W)] for y in range(PHYS_H)]
    return ConvertedFrame(
        label=label,
        source=source,
        normal_bytes=pack_physical_rows(normal),
        rotated_bytes=pack_physical_rows(rotated),
    )


def frame_bytes_to_portrait(normal_bytes: bytes) -> List[List[int]]:
    """Decode packed normal 140x68 C-array bytes back to 68x140 portrait grid."""
    phys = unpack_physical_rows(normal_bytes)
    return [[phys[px][PHYS_W - 1 - py] for px in range(PORTRAIT_W)] for py in range(PORTRAIT_H)]


def _format_hex_block(data: bytes, bytes_per_line: int = ROW_STRIDE, indent: str = "        ") -> str:
    lines: List[str] = []
    for i in range(0, len(data), bytes_per_line):
        chunk = data[i : i + bytes_per_line]
        lines.append(indent + ", ".join(f"0x{b:02x}" for b in chunk) + ",")
    return "\n".join(lines)


def _render_single_descriptor(symbol: str, frame: ConvertedFrame) -> str:
    macro = f"LV_ATTRIBUTE_IMG_{symbol.upper()}"
    return (
        f"#ifndef {macro}\n"
        f"#define {macro}\n"
        f"#endif\n"
        f"\n"
        f"const LV_ATTRIBUTE_MEM_ALIGN LV_ATTRIBUTE_LARGE_CONST {macro} uint8_t\n"
        f"    {symbol}_map[] = {{\n"
        f"#if CONFIG_SHARP_MIP_WIDGET_INVERTED\n"
        f"        0xff, 0xff, 0xff, 0xff, /*Color of index 0*/\n"
        f"        0x00, 0x00, 0x00, 0xff, /*Color of index 1*/\n"
        f"#else\n"
        f"        0x00, 0x00, 0x00, 0xff, /*Color of index 0*/\n"
        f"        0xff, 0xff, 0xff, 0xff, /*Color of index 1*/\n"
        f"#endif\n"
        f"\n"
        f"#ifdef CONFIG_SHARP_MIP_ROTATE_180\n"
        f"{_format_hex_block(frame.rotated_bytes)}\n"
        f"#else\n"
        f"{_format_hex_block(frame.normal_bytes)}\n"
        f"#endif\n"
        f"}};\n"
        f"\n"
        f"const lv_img_dsc_t {symbol} = {{\n"
        f"    .header.cf = LV_IMG_CF_INDEXED_1BIT,\n"
        f"    .header.always_zero = 0,\n"
        f"    .header.reserved = 0,\n"
        f"    .header.w = {PHYS_W},\n"
        f"    .header.h = {PHYS_H},\n"
        f"    .data_size = {frame.data_size},\n"
        f"    .data = {symbol}_map,\n"
        f"}};\n"
    )


def render_c_source(
    symbol: str,
    frames: Sequence[ConvertedFrame],
    dither: str,
    threshold: int,
    license_id: Optional[str] = None,
    copyright_notice: Optional[str] = None,
) -> str:
    """Render LVGL 8 C source matching boards/shields/sharp_mip/widgets/art.c."""
    _validate_c_identifier(symbol)
    if not frames:
        raise ValueError("At least one frame is required")
    if len(frames) > 127:
        raise ValueError(f"LVGL 8 lv_animimg supports at most 127 frames (got {len(frames)})")

    license_line = f" * SPDX-License-Identifier: {license_id}\n" if license_id else " * SPDX-License-Identifier: UNLICENSED-REVIEW-REQUIRED\n"
    copyright_line = f" * Copyright: {copyright_notice}\n" if copyright_notice else ""

    header = (
        "/*\n"
        " *\n"
        " * Generated by scripts/convert_display_art.py\n"
        f" * Symbol: {symbol} | Frames: {len(frames)} | Physical: {PHYS_W}x{PHYS_H}\n"
        f" * Stride: {ROW_STRIDE} B/row | Data size: {FRAME_DATA_SIZE} B/frame "
        f"(8 B palette + {PIXEL_BYTES} B pixels)\n"
        f" * Binarization: {dither} (threshold={threshold})\n"
        f"{copyright_line}"
        f"{license_line}"
        " *\n"
        " */\n"
        "\n"
        "#include <lvgl.h>\n"
        "\n"
        "#ifndef LV_ATTRIBUTE_MEM_ALIGN\n"
        "#define LV_ATTRIBUTE_MEM_ALIGN\n"
        "#endif\n"
        "\n"
    )

    if len(frames) == 1:
        return header + _render_single_descriptor(symbol, frames[0])

    parts = [header]
    frame_syms: List[str] = []
    for idx, frame in enumerate(frames):
        fsym = f"{symbol}_frame_{idx}"
        frame_syms.append(fsym)
        parts.append(_render_single_descriptor(fsym, frame))
        parts.append("\n")

    refs = "\n".join(f"    &{fsym}," for fsym in frame_syms)
    parts.append(
        f"const void *{symbol}_frames[] = {{\n"
        f"{refs}\n"
        f"}};\n"
        f"\n"
        f"const uint8_t {symbol}_frame_count = {len(frames)};\n"
    )
    return "".join(parts)


def render_svg_preview(normal_bytes: bytes, scale: int = 4) -> str:
    """Render deterministic 1-bit SVG portrait preview decoded directly from C-array bits."""
    portrait = frame_bytes_to_portrait(normal_bytes)
    w = PORTRAIT_W * scale
    h = PORTRAIT_H * scale
    rects: List[str] = []
    for py, row in enumerate(portrait):
        x = 0
        while x < PORTRAIT_W:
            if row[x] == 0:
                start = x
                while x < PORTRAIT_W and row[x] == 0:
                    x += 1
                run = x - start
                rects.append(
                    f'<rect x="{start * scale}" y="{py * scale}" '
                    f'width="{run * scale}" height="{scale}"/>'
                )
            else:
                x += 1
    body = "".join(rects)
    return (
        f'<svg xmlns="http://www.w3.org/2000/svg" '
        f'width="{w}" height="{h}" viewBox="0 0 {w} {h}" '
        f'shape-rendering="crispEdges">'
        f'<rect width="{w}" height="{h}" fill="#ffffff"/>'
        f'<g fill="#000000">{body}</g>'
        f"</svg>\n"
    )


def render_png_preview(normal_bytes: bytes) -> bytes:
    """Render deterministic 1-bit grayscale PNG portrait preview from C-array bits."""
    portrait = frame_bytes_to_portrait(normal_bytes)
    pixels = [255 if bit else 0 for row in portrait for bit in row]
    return write_png_stdlib(GrayImage(width=PORTRAIT_W, height=PORTRAIT_H, pixels=pixels))


def format_report(symbol: str, frames: Sequence[ConvertedFrame]) -> str:
    """Return exact per-frame and total flash byte counts."""
    lines = [
        f"Asset report for '{symbol}' ({len(frames)} frame(s), {PHYS_W}x{PHYS_H} LV_IMG_CF_INDEXED_1BIT):",
        f"  Palette per frame:   {PALETTE_BYTES} B (2 x 4 B BGRA; one branch compiled)",
        f"  Pixel data per frame:{PIXEL_BYTES:5d} B ({ROW_STRIDE} B/row x {PHYS_H} rows; one rotation branch compiled)",
        f"  data_size per frame: {FRAME_DATA_SIZE} B",
    ]
    total = 0
    for idx, frame in enumerate(frames):
        total += frame.data_size
        lines.append(
            f"  Frame {idx} ({frame.label}): {frame.data_size} B "
            f"(palette {PALETTE_BYTES} B + pixels {len(frame.normal_bytes)} B) <- {frame.source}"
        )
    lines.append(f"  Total pixel+palette flash: {total} B ({total / 1024:.2f} KiB)")
    lines.append("  Note: lv_img_dsc_t struct metadata adds ~12 B/frame (32-bit target).")
    return "\n".join(lines)


def convert_paths(
    symbol: str,
    frame_paths: Sequence[Path],
    dither: str = "threshold",
    threshold: int = 128,
    invert: bool = False,
    resize: bool = False,
    use_pil: bool = True,
) -> List[ConvertedFrame]:
    _validate_c_identifier(symbol)
    frames: List[ConvertedFrame] = []
    for idx, path in enumerate(frame_paths):
        img = load_image(path, use_pil=use_pil)
        if img.width != PORTRAIT_W or img.height != PORTRAIT_H:
            if not resize:
                raise ValueError(
                    f"{path}: expected {PORTRAIT_W}x{PORTRAIT_H} portrait image, "
                    f"got {img.width}x{img.height} (pass --resize to scale)"
                )
            img = resize_gray(img, PORTRAIT_W, PORTRAIT_H, use_pil=use_pil)
        portrait = binarize_portrait(
            img,
            dither=dither,
            threshold=threshold,
            invert=invert,
            use_pil=use_pil,
        )
        label = symbol if len(frame_paths) == 1 else f"{symbol}_frame_{idx}"
        frames.append(portrait_to_frame(portrait, label=label, source=str(path)))
    return frames


def write_previews(
    symbol: str,
    frames: Sequence[ConvertedFrame],
    preview_dir: Path,
    preview_format: str = "svg",
) -> List[Path]:
    preview_dir.mkdir(parents=True, exist_ok=True)
    written: List[Path] = []
    for idx, frame in enumerate(frames):
        stem = symbol if len(frames) == 1 else f"{symbol}_frame_{idx}"
        out_path = preview_dir / f"{stem}.{preview_format}"
        if preview_format == "svg":
            out_path.write_text(render_svg_preview(frame.normal_bytes), encoding="utf-8")
        elif preview_format == "png":
            out_path.write_bytes(render_png_preview(frame.normal_bytes))
        else:
            raise ValueError(f"Unsupported preview format: {preview_format!r}")
        written.append(out_path)
    return written


def _extract_c_hex_bytes(section: str) -> bytes:
    return bytes(int(tok, 16) for tok in re.findall(r"0x([0-9a-fA-F]{2})", section))


def _make_synthetic_portrait_png(width: int = PORTRAIT_W, height: int = PORTRAIT_H) -> Tuple[bytes, List[List[int]]]:
    """Generate a deterministic asymmetric 68x140 RGBA PNG in memory."""
    rgba = bytearray(width * height * 4)
    expected: List[List[int]] = []
    for y in range(height):
        row: List[int] = []
        for x in range(width):
            # Asymmetric pattern so any rotation/mirror bug fails immediately:
            # border + top-left marker + diagonal band + inner rectangle
            is_border = x in (0, width - 1) or y in (0, height - 1)
            is_marker = 3 <= x <= 14 and 3 <= y <= 18
            is_diag = abs(y - 2 * x) <= 2
            is_bar = 40 <= x <= 55 and 100 <= y <= 125
            black = is_border or is_marker or is_diag or is_bar
            val = 0 if black else 255
            row.append(0 if black else 1)
            idx = (y * width + x) * 4
            rgba[idx] = val
            rgba[idx + 1] = val
            rgba[idx + 2] = val
            rgba[idx + 3] = 255
        expected.append(row)
    return write_rgba_png_stdlib(width, height, bytes(rgba)), expected


def run_self_test() -> int:
    """Verify stdlib PNG path, descriptor format, rotation math, --report, and --preview."""
    png_bytes, expected_portrait = _make_synthetic_portrait_png()

    # 1. Pure-stdlib PNG decoding check (even when Pillow is installed)
    decoded = read_png_stdlib(png_bytes)
    assert decoded.width == PORTRAIT_W and decoded.height == PORTRAIT_H
    assert len(decoded.pixels) == PORTRAIT_W * PORTRAIT_H

    # 2. Verify Pillow path matches stdlib path when Pillow is installed
    with tempfile.TemporaryDirectory(prefix="sharp_mip_selftest_") as tmp:
        tmp_path = Path(tmp)
        frame0 = tmp_path / "synth_0.png"
        frame1 = tmp_path / "synth_1.png"
        frame0.write_bytes(png_bytes)

        # Second distinct frame (inverted)
        inv_png, _ = _make_synthetic_portrait_png()
        inv_gray = read_png_stdlib(inv_png)
        frame1.write_bytes(write_png_stdlib(GrayImage(inv_gray.width, inv_gray.height, [255 - p for p in inv_gray.pixels])))

        # Test pure-stdlib conversion
        frames_std = convert_paths("test_art", [frame0], use_pil=False)
        assert len(frames_std) == 1
        assert frames_std[0].data_size == 1232
        assert len(frames_std[0].normal_bytes) == 1224
        assert len(frames_std[0].rotated_bytes) == 1224

        if HAS_PIL:
            frames_pil = convert_paths("test_art", [frame0], use_pil=True)
            assert frames_pil[0].normal_bytes == frames_std[0].normal_bytes
            assert frames_pil[0].rotated_bytes == frames_std[0].rotated_bytes

        # 3. Verify C output contract matches boards/shields/sharp_mip/widgets/art.c
        c_src = render_c_source("test_art", frames_std, dither="threshold", threshold=128)
        for token in (
            "#include <lvgl.h>",
            "LV_IMG_CF_INDEXED_1BIT",
            ".header.w = 140,",
            ".header.h = 68,",
            ".data_size = 1232,",
            "const lv_img_dsc_t test_art =",
            "#if CONFIG_SHARP_MIP_WIDGET_INVERTED",
            "0xff, 0xff, 0xff, 0xff, /*Color of index 0*/",
            "0x00, 0x00, 0x00, 0xff, /*Color of index 1*/",
            "#ifdef CONFIG_SHARP_MIP_ROTATE_180",
        ):
            assert token in c_src, f"Missing expected C token: {token}"

        rot_match = re.search(
            r"#ifdef CONFIG_SHARP_MIP_ROTATE_180\s*(.*?)#else\s*(.*?)#endif",
            c_src,
            re.S,
        )
        assert rot_match is not None, "Missing ROTATE_180 #ifdef/#else/#endif block"
        rot_bytes = _extract_c_hex_bytes(rot_match.group(1))
        norm_bytes = _extract_c_hex_bytes(rot_match.group(2))
        assert len(rot_bytes) == 1224 and len(norm_bytes) == 1224

        # Padding low nibble must be 0 on every row
        assert all((norm_bytes[y * ROW_STRIDE + 17] & 0x0F) == 0 for y in range(PHYS_H))
        assert all((rot_bytes[y * ROW_STRIDE + 17] & 0x0F) == 0 for y in range(PHYS_H))

        # Exact 180-degree rotation identity across all 140x68 pixels
        norm_grid = unpack_physical_rows(norm_bytes)
        rot_grid = unpack_physical_rows(rot_bytes)
        for y in range(PHYS_H):
            for x in range(PHYS_W):
                assert rot_grid[y][x] == norm_grid[PHYS_H - 1 - y][PHYS_W - 1 - x]

        # Round-trip back to 68x140 portrait must match synthetic source bit-for-bit
        rt_portrait = frame_bytes_to_portrait(norm_bytes)
        assert rt_portrait == expected_portrait, "Portrait round-trip mismatch"

        # 4. Verify --report does NOT write --out file and reports exact byte counts
        report_out = tmp_path / "should_not_exist.c"
        preview_dir_svg = tmp_path / "preview_svg"
        rc = main(
            [
                "--name",
                "test_art",
                "--frames",
                str(frame0),
                "--out",
                str(report_out),
                "--preview",
                str(preview_dir_svg),
                "--report",
            ]
        )
        assert rc == 0
        assert not report_out.exists(), "--report must not write --out"
        assert not preview_dir_svg.exists(), "--report must not write --preview"

        # 5. Verify --preview SVG and PNG are deterministic and match C-array bits 1:1
        preview_dir_svg_b = tmp_path / "preview_svg_b"
        preview_dir_png = tmp_path / "preview_png"
        assert main(["--name", "test_art", "--frames", str(frame0), "--preview", str(preview_dir_svg)]) == 0
        assert main(["--name", "test_art", "--frames", str(frame0), "--preview", str(preview_dir_svg_b)]) == 0
        svg_a = (preview_dir_svg / "test_art.svg").read_text(encoding="utf-8")
        svg_b = (preview_dir_svg_b / "test_art.svg").read_text(encoding="utf-8")
        assert svg_a == svg_b and "<svg" in svg_a and "width=\"272\"" in svg_a and "height=\"560\"" in svg_a

        assert (
            main(
                [
                    "--name",
                    "test_art",
                    "--frames",
                    str(frame0),
                    "--preview",
                    str(preview_dir_png),
                    "--preview-format",
                    "png",
                ]
            )
            == 0
        )
        prev_img = read_png_stdlib((preview_dir_png / "test_art.png").read_bytes())
        assert prev_img.width == PORTRAIT_W and prev_img.height == PORTRAIT_H
        prev_bits = [
            [1 if prev_img.get(px, py) >= 128 else 0 for px in range(PORTRAIT_W)]
            for py in range(PORTRAIT_H)
        ]
        assert prev_bits == expected_portrait, "PNG preview bits do not match C array 1:1"

        # 6. Verify multi-frame output + exact flash count (2 * 1232 = 2464)
        multi_out = tmp_path / "anim.c"
        assert (
            main(
                [
                    "--name",
                    "anim",
                    "--frames",
                    str(frame0),
                    str(frame1),
                    "--out",
                    str(multi_out),
                ]
            )
            == 0
        )
        multi_src = multi_out.read_text(encoding="utf-8")
        assert multi_src.count(".data_size = 1232,") == 2
        assert "const uint8_t anim_frame_count = 2;" in multi_src
        assert "const void *anim_frames[] =" in multi_src

        # 7. Verify strict size validation rejects non-68x140 without --resize
        bad_png = tmp_path / "bad_size.png"
        bad_png.write_bytes(write_png_stdlib(GrayImage(16, 16, [255] * 256)))
        rejected = False
        try:
            convert_paths("bad_art", [bad_png], resize=False, use_pil=False)
        except ValueError:
            rejected = True
        assert rejected, "Expected ValueError for non-68x140 input without --resize"
        resized_frames = convert_paths("bad_art", [bad_png], resize=True, use_pil=False)
        assert resized_frames[0].data_size == 1232

    pil_status = "enabled" if HAS_PIL else "absent (stdlib fallback tested)"
    print(f"SELF-TEST OK (Pillow: {pil_status}; data_size=1232; rotation/padding/preview/report/multi-frame verified)")
    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Convert 68x140 portrait art into LVGL 8 indexed 1-bit C arrays for sharp_mip."
    )
    parser.add_argument("--name", help="C symbol base name (e.g. my_art)")
    parser.add_argument("--frames", nargs="+", type=Path, help="Input PNG/PBM frame path(s)")
    parser.add_argument("--out", type=Path, help="Output C source file path")
    parser.add_argument(
        "--report",
        action="store_true",
        help="Print exact per-frame and total flash byte counts without writing output files",
    )
    parser.add_argument(
        "--preview",
        type=Path,
        help="Directory to export deterministic 1-bit previews matching packed C-array bits",
    )
    parser.add_argument(
        "--preview-format",
        choices=("svg", "png"),
        default="svg",
        help="Preview file format (default: svg)",
    )
    parser.add_argument(
        "--dither",
        choices=("threshold", "floyd-steinberg"),
        default="threshold",
        help="Binarization mode (default: threshold; floyd-steinberg uses Pillow if installed)",
    )
    parser.add_argument(
        "--threshold",
        type=int,
        default=128,
        help="Threshold 0..255 for threshold binarization (default: 128)",
    )
    parser.add_argument(
        "--invert",
        action="store_true",
        help="Invert pixel polarity before packing",
    )
    parser.add_argument(
        "--resize",
        action="store_true",
        help="Resize non-68x140 inputs to 68x140 instead of failing validation",
    )
    parser.add_argument(
        "--no-pil",
        action="store_true",
        help="Force pure-stdlib PNG/PBM decoder and threshold fallback",
    )
    parser.add_argument(
        "--self-test",
        action="store_true",
        help="Run built-in verification using a synthetic 68x140 PNG in memory",
    )
    parser.add_argument(
        "--license",
        dest="license_id",
        default=None,
        help="SPDX license identifier to stamp in generated C output",
    )
    parser.add_argument(
        "--copyright",
        dest="copyright_notice",
        default=None,
        help="Copyright attribution line to stamp in generated C output",
    )
    return parser


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)

    if args.self_test:
        return run_self_test()

    if not args.name or not args.frames:
        parser.error("--name and --frames are required (unless using --self-test)")

    if not (0 <= args.threshold <= 255):
        parser.error("--threshold must be between 0 and 255")

    try:
        frames = convert_paths(
            symbol=args.name,
            frame_paths=args.frames,
            dither=args.dither,
            threshold=args.threshold,
            invert=args.invert,
            resize=args.resize,
            use_pil=not args.no_pil,
        )

        if args.report:
            print(format_report(args.name, frames))
            return 0

        if not args.out and not args.preview:
            parser.error("Specify --out, --preview, or --report")

        if args.out:
            c_src = render_c_source(
                symbol=args.name,
                frames=frames,
                dither=args.dither,
                threshold=args.threshold,
                license_id=args.license_id,
                copyright_notice=args.copyright_notice,
            )
            args.out.parent.mkdir(parents=True, exist_ok=True)
            args.out.write_text(c_src, encoding="utf-8")
            print(f"Wrote {args.out} ({len(frames)} frame(s), {len(frames) * FRAME_DATA_SIZE} B data)")

        if args.preview:
            written = write_previews(
                symbol=args.name,
                frames=frames,
                preview_dir=args.preview,
                preview_format=args.preview_format,
            )
            print(f"Wrote {len(written)} preview file(s) to {args.preview}")
    except (ValueError, OSError, zlib.error, RuntimeError) as exc:
        parser.error(str(exc))

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
