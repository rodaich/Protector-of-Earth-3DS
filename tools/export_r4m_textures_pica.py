#!/usr/bin/env python3
"""Export validated R4M PNG variants to experimental PICA200 RGBA8 tiled blobs.

The exporter uses 8x8 tiles with Morton order inside each tile and row-major
tile placement. This is a documented working hypothesis for the harness, not
a claim that the original game's texture layout has been fully identified.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import struct
import zlib

PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
MAX_TEXTURE_DIMENSION = 1024
TILE = 8


def _paeth(a: int, b: int, c: int) -> int:
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    return a if pa <= pb and pa <= pc else b if pb <= pc else c


def decode_rgba8_png(path: pathlib.Path) -> tuple[int, int, bytes]:
    data = path.read_bytes()
    if not data.startswith(PNG_SIGNATURE):
        raise ValueError(f"{path}: invalid PNG signature")
    pos = len(PNG_SIGNATURE)
    width = height = None
    compressed = bytearray()
    saw_iend = False
    while pos < len(data):
        if pos + 12 > len(data):
            raise ValueError(f"{path}: truncated PNG chunk")
        size = struct.unpack_from(">I", data, pos)[0]
        tag = data[pos + 4:pos + 8]
        end = pos + 12 + size
        if end > len(data):
            raise ValueError(f"{path}: chunk exceeds file bounds")
        payload = data[pos + 8:pos + 8 + size]
        expected_crc = struct.unpack_from(">I", data, pos + 8 + size)[0]
        if zlib.crc32(tag + payload) & 0xffffffff != expected_crc:
            raise ValueError(f"{path}: CRC mismatch in {tag!r}")
        if tag == b"IHDR":
            if width is not None or size != 13:
                raise ValueError(f"{path}: invalid IHDR")
            width, height, depth, color, comp, filt, interlace = struct.unpack(">IIBBBBB", payload)
            if depth != 8 or color != 6 or comp != 0 or filt != 0 or interlace != 0:
                raise ValueError(f"{path}: only non-interlaced RGBA8 PNG is supported")
            if not (1 <= width <= MAX_TEXTURE_DIMENSION and 1 <= height <= MAX_TEXTURE_DIMENSION):
                raise ValueError(f"{path}: dimensions outside supported range")
        elif tag == b"IDAT":
            if width is None or saw_iend:
                raise ValueError(f"{path}: IDAT outside image data")
            compressed.extend(payload)
        elif tag == b"IEND":
            if size != 0:
                raise ValueError(f"{path}: malformed IEND")
            saw_iend = True
            pos = end
            break
        pos = end
    if width is None or not saw_iend or pos != len(data):
        raise ValueError(f"{path}: incomplete PNG structure")
    stride = width * 4
    raw = zlib.decompress(bytes(compressed))
    if len(raw) != height * (stride + 1):
        raise ValueError(f"{path}: decompressed image length mismatch")
    pixels = bytearray(height * stride)
    src = 0
    for y in range(height):
        filt = raw[src]
        src += 1
        row = bytearray(raw[src:src + stride])
        src += stride
        prev = pixels[(y - 1) * stride:y * stride] if y else bytes(stride)
        for x in range(stride):
            left = row[x - 4] if x >= 4 else 0
            up = prev[x]
            upper_left = prev[x - 4] if x >= 4 else 0
            if filt == 1:
                row[x] = (row[x] + left) & 255
            elif filt == 2:
                row[x] = (row[x] + up) & 255
            elif filt == 3:
                row[x] = (row[x] + ((left + up) // 2)) & 255
            elif filt == 4:
                row[x] = (row[x] + _paeth(left, up, upper_left)) & 255
            elif filt != 0:
                raise ValueError(f"{path}: unsupported PNG row filter {filt}")
        pixels[y * stride:(y + 1) * stride] = row
    return width, height, bytes(pixels)


def next_power_of_two(value: int) -> int:
    return 1 << (value - 1).bit_length()


def morton8(x: int, y: int) -> int:
    if not (0 <= x < TILE and 0 <= y < TILE):
        raise ValueError("Morton coordinate outside 8x8 tile")
    return ((y & 1) | ((x & 1) << 1) |
            ((y & 2) << 1) | ((x & 2) << 2) |
            ((y & 4) << 2) | ((x & 4) << 3))


def swizzle_rgba8_tiled(pixels: bytes, width: int, height: int,
                        padded_width: int | None = None,
                        padded_height: int | None = None) -> bytes:
    if width < 1 or height < 1 or len(pixels) != width * height * 4:
        raise ValueError("invalid RGBA pixel buffer or dimensions")
    pw = padded_width or max(TILE, next_power_of_two(width))
    ph = padded_height or max(TILE, next_power_of_two(height))
    if pw < width or ph < height or pw % TILE or ph % TILE:
        raise ValueError("padded dimensions must contain image and be multiples of 8")
    out = bytearray(pw * ph * 4)
    tiles_per_row = pw // TILE
    for y in range(height):
        for x in range(width):
            tile_index = (y // TILE) * tiles_per_row + (x // TILE)
            pixel_index = tile_index * (TILE * TILE) + morton8(x % TILE, y % TILE)
            src = (y * width + x) * 4
            dst = pixel_index * 4
            red, green, blue, alpha = pixels[src:src + 4]
            out[dst:dst + 4] = bytes((alpha, blue, green, red))
    return bytes(out)


def export_manifest(manifest_path: pathlib.Path, output_dir: pathlib.Path) -> dict:
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    texture_dir = manifest_path.parent.resolve()
    output_dir.mkdir(parents=True, exist_ok=True)
    outputs = []
    for texture in manifest.get("textures", []):
        for variant in texture.get("variants", []):
            name = variant.get("png")
            if not isinstance(name, str) or pathlib.PurePath(name).name != name:
                raise ValueError("manifest PNG path must be a plain filename")
            source = (texture_dir / name).resolve()
            if source.parent != texture_dir or not source.is_file() or source.is_symlink():
                raise ValueError(f"unsafe or missing PNG variant: {name}")
            width, height, rgba = decode_rgba8_png(source)
            if width != texture.get("width") or height != texture.get("height"):
                raise ValueError(f"{name}: dimensions disagree with texture manifest")
            padded_width = max(TILE, next_power_of_two(width))
            padded_height = max(TILE, next_power_of_two(height))
            blob = swizzle_rgba8_tiled(rgba, width, height, padded_width, padded_height)
            stem = pathlib.Path(name).stem
            output_name = stem + ".pica_tex"
            target = output_dir / output_name
            header = struct.pack("<4sHHHHHH", b"P2TX", 1, 1, width, height, padded_width, padded_height)
            target.write_bytes(header + blob)
            outputs.append({
                "source_png": name, "output": output_name,
                "width": width, "height": height,
                "gpu_width": padded_width, "gpu_height": padded_height,
                "format": "GPU_RGBA8_ABGR_BYTE_ORDER",
                "container": "P2TX v1",
                "layout": "8x8 tiles, row-major tiles, Morton pixels (row bit first)",
                "uv_scale": [width / padded_width, height / padded_height],
                "bytes": len(blob), "sha256": hashlib.sha256(blob).hexdigest()
            })
    report = {
        "format": "r4m-to-pica200-textures-v2",
        "source_manifest": manifest_path.name,
        "texture_variants_exported": len(outputs),
        "status": "PICA200 8x8 Morton layout and ABGR byte order encoded; verify extracted source textures and UVs on hardware",
        "textures": outputs
    }
    (output_dir / "pica_textures_manifest.json").write_text(
        json.dumps(report, indent=2), encoding="utf-8")
    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--manifest", type=pathlib.Path, required=True,
                        help="textures_manifest.json emitted by extract_r4m_textures.py")
    parser.add_argument("--out", type=pathlib.Path, default=pathlib.Path("pica_textures"))
    args = parser.parse_args()
    report = export_manifest(args.manifest, args.out)
    print(json.dumps({"texture_variants_exported": report["texture_variants_exported"],
                      "output": str(args.out), "status": report["status"]}, indent=2))


if __name__ == "__main__":
    main()
