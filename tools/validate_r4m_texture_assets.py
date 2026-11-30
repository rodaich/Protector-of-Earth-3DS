#!/usr/bin/env python3
"""Validate extracted R4M texture PNG variants and their manifest references."""
from __future__ import annotations

import argparse
import json
import pathlib
import struct
import zlib


PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"


def inspect_png(path: pathlib.Path) -> dict:
    raw = path.read_bytes()
    if not raw.startswith(PNG_SIGNATURE):
        raise ValueError(f"{path}: invalid PNG signature")
    offset = len(PNG_SIGNATURE)
    width = height = color_type = bit_depth = None
    idat = bytearray()
    seen_ihdr = seen_iend = False
    while offset < len(raw):
        if offset + 12 > len(raw):
            raise ValueError(f"{path}: truncated PNG chunk header")
        length = struct.unpack_from(">I", raw, offset)[0]
        tag = raw[offset + 4:offset + 8]
        end = offset + 12 + length
        if end > len(raw):
            raise ValueError(f"{path}: truncated {tag!r} chunk")
        payload = raw[offset + 8:offset + 8 + length]
        expected_crc = struct.unpack_from(">I", raw, offset + 8 + length)[0]
        actual_crc = zlib.crc32(tag + payload) & 0xFFFFFFFF
        if actual_crc != expected_crc:
            raise ValueError(f"{path}: CRC mismatch in {tag.decode('ascii', 'replace')}")
        if not seen_ihdr:
            if tag != b"IHDR" or length != 13:
                raise ValueError(f"{path}: IHDR must be the first chunk")
            width, height, bit_depth, color_type, compression, filtering, interlace = struct.unpack(">IIBBBBB", payload)
            if width < 1 or height < 1 or bit_depth != 8 or color_type != 6:
                raise ValueError(f"{path}: expected non-empty 8-bit RGBA PNG")
            if (compression, filtering, interlace) != (0, 0, 0):
                raise ValueError(f"{path}: unsupported PNG coding mode")
            seen_ihdr = True
        elif tag == b"IHDR":
            raise ValueError(f"{path}: duplicate IHDR")
        elif tag == b"IDAT":
            if seen_iend:
                raise ValueError(f"{path}: IDAT after IEND")
            idat.extend(payload)
        elif tag == b"IEND":
            if length != 0:
                raise ValueError(f"{path}: invalid IEND")
            seen_iend = True
            offset = end
            break
        offset = end
    if not seen_ihdr or not seen_iend or offset != len(raw) or not idat:
        raise ValueError(f"{path}: incomplete PNG stream")
    try:
        pixels = zlib.decompress(bytes(idat))
    except zlib.error as exc:
        raise ValueError(f"{path}: invalid compressed image data: {exc}") from exc
    stride = width * 4
    if len(pixels) != height * (stride + 1):
        raise ValueError(f"{path}: decompressed pixel data has unexpected length")
    if any(pixels[row * (stride + 1)] > 4 for row in range(height)):
        raise ValueError(f"{path}: invalid PNG row filter")
    return {"file": path.name, "width": width, "height": height,
            "rgba_bytes": width * height * 4, "png_bytes": len(raw),
            "status": "PNG_RGBA8_VALID"}


def validate_manifest(manifest_path: pathlib.Path) -> dict:
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    base = manifest_path.parent.resolve()
    checked = []
    for texture in manifest.get("textures", []):
        width, height = texture.get("width"), texture.get("height")
        variants = texture.get("variants")
        if not isinstance(variants, list) or not variants:
            raise ValueError(f"texture {texture.get('index')}: no PNG variants listed")
        for variant in variants:
            name = variant.get("png")
            if not isinstance(name, str) or pathlib.PurePath(name).name != name:
                raise ValueError("manifest PNG path must be a simple filename")
            path = (base / name).resolve()
            if path.parent != base or not path.is_file():
                raise ValueError(f"manifest PNG missing or outside texture directory: {name}")
            info = inspect_png(path)
            if (info["width"], info["height"]) != (width, height):
                raise ValueError(f"{name}: dimensions disagree with texture manifest")
            checked.append(info)
    return {"texture_count": len(manifest.get("textures", [])),
            "png_variant_count": len(checked), "variants": checked,
            "status": "ALL_TEXTURE_PNG_VARIANTS_VALID"}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=pathlib.Path)
    args = parser.parse_args()
    print(json.dumps(validate_manifest(args.manifest), indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
