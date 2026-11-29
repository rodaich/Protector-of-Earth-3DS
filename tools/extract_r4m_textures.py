#!/usr/bin/env python3
"""Extract sample-derived CLUT4/CLUT8 textures from a BIGB R4M file-info block.

Texture records observed in Ben 10's 11_01.r4m:
  +0x00 magic 0x00623800
  +0x04/+0x08 width/height
  +0x14 palette offset, +0x18 PSP storage code (4=T4, 5=T8)
  +0x20 pixel-index offset
The palette is 32-bit RGBA. Pixel data is PSP-swizzled in 16-byte x 8-row
blocks. Both T4 nibble orders are exported until the game-side order is
confirmed by a rendered reference.
"""
from __future__ import annotations
import argparse, hashlib, json, pathlib, struct, zlib

MAGIC = 0x00623800
MAX_DIMENSION = 4096

def psp_unswizzle(data: bytes, width: int, height: int, bits_per_pixel: int) -> bytes:
    row_bytes = width if bits_per_pixel == 8 else (width + 1) // 2
    if row_bytes % 16 or height % 8:
        raise ValueError("texture dimensions do not align to PSP 16-byte x 8-row swizzle blocks")
    blocks_per_row = row_bytes // 16
    out = bytearray(len(data))
    for y in range(height):
        block_y, inner_y = divmod(y, 8)
        for byte_x in range(row_bytes):
            block_x, inner_x = divmod(byte_x, 16)
            src = (block_y * blocks_per_row + block_x) * 128 + inner_y * 16 + inner_x
            out[y * row_bytes + byte_x] = data[src]
    return bytes(out)

def expand_indices(indices: bytes, width: int, height: int, bpp: int,
                   palette: list[tuple[int, int, int, int]], low_nibble_first: bool = True) -> bytes:
    count = width * height
    rgba = bytearray(count * 4)
    for i in range(count):
        if bpp == 8:
            index = indices[i]
        else:
            packed = indices[i // 2]
            low, high = packed & 0x0F, packed >> 4
            index = low if ((i % 2 == 0) == low_nibble_first) else high
        if index >= len(palette):
            raise ValueError(f"palette index {index} exceeds {len(palette)} entries")
        rgba[i * 4:i * 4 + 4] = bytes(palette[index])
    return bytes(rgba)

def write_png(path: pathlib.Path, width: int, height: int, rgba: bytes) -> None:
    def chunk(tag: bytes, payload: bytes) -> bytes:
        return struct.pack(">I", len(payload)) + tag + payload + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF)
    rows = b"".join(b"\\0" + rgba[y * width * 4:(y + 1) * width * 4] for y in range(height))
    png = (b"\\x89PNG\\r\\n\\x1a\\n" +
           chunk(b"IHDR", struct.pack(">2I5B", width, height, 8, 6, 0, 0, 0)) +
           chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b""))
    path.write_bytes(png)

def extract(file_info_path: pathlib.Path, relocation_path: pathlib.Path, out_dir: pathlib.Path) -> dict:
    file_info = file_info_path.read_bytes()
    reloc_data = relocation_path.read_bytes()
    if len(reloc_data) % 4:
        raise ValueError("relocation stream is not uint32-aligned")
    relocations = struct.unpack("<" + "I" * (len(reloc_data) // 4), reloc_data)
    refs = []
    for i, value in enumerate(relocations):
        if value == 0x80000001:
            if i + 1 >= len(relocations):
                raise ValueError("truncated texture relocation")
            refs.append((i, relocations[i + 1]))

    out_dir.mkdir(parents=True, exist_ok=True)
    records = []
    for index, (reloc_index, record_offset) in enumerate(refs):
        if record_offset + 0x30 > len(file_info):
            raise ValueError(f"texture record at {record_offset:#x} is out of bounds")
        magic, width, height, _u0, _u1, palette_offset, storage, flags, pixel_offset = struct.unpack_from("<9I", file_info, record_offset)
        if magic != MAGIC:
            raise ValueError(f"unexpected texture magic {magic:#x} at {record_offset:#x}")
        if not (1 <= width <= MAX_DIMENSION and 1 <= height <= MAX_DIMENSION):
            raise ValueError(f"invalid texture dimensions {width}x{height}")
        if storage not in (4, 5):
            raise ValueError(f"unsupported PSP storage code {storage} at {record_offset:#x}")
        bpp = 4 if storage == 4 else 8
        palette_count = 16 if bpp == 4 else 256
        palette_size = palette_count * 4
        pixel_size = (width * height * bpp + 7) // 8
        if palette_offset + palette_size > len(file_info) or pixel_offset + pixel_size > len(file_info):
            raise ValueError(f"texture payload out of bounds at record {record_offset:#x}")
        palette = [tuple(file_info[palette_offset + i * 4:palette_offset + i * 4 + 4]) for i in range(palette_count)]
        raw_indices = file_info[pixel_offset:pixel_offset + pixel_size]
        stem = f"tex_{index:02d}_{width}x{height}_clut{bpp}"
        (out_dir / (stem + ".palette.rgba")).write_bytes(file_info[palette_offset:palette_offset + palette_size])
        (out_dir / (stem + ".indices.bin")).write_bytes(raw_indices)
        variants = []

        def save_variant(layout: str, stream: bytes, low_nibble: bool) -> None:
            rgba = expand_indices(stream, width, height, bpp, palette, low_nibble)
            suffix = "_lo" if bpp == 4 and low_nibble else "_hi" if bpp == 4 else ""
            name = f"{stem}_{layout}{suffix}.png"
            write_png(out_dir / name, width, height, rgba)
            variants.append({"layout": layout, "nibble_low_first": low_nibble if bpp == 4 else None, "png": name})

        for nibble in ([True, False] if bpp == 4 else [True]):
            save_variant("linear", raw_indices, nibble)
        row_bytes = width if bpp == 8 else (width + 1) // 2
        if row_bytes % 16 == 0 and height % 8 == 0:
            linear = psp_unswizzle(raw_indices, width, height, bpp)
            for nibble in ([True, False] if bpp == 4 else [True]):
                save_variant("psp_swizzled", linear, nibble)

        records.append({
            "index": index, "relocation_word_index": reloc_index, "record_offset": record_offset,
            "width": width, "height": height, "storage_code": storage,
            "format": "GU_PSM_T4 / CLUT4" if bpp == 4 else "GU_PSM_T8 / CLUT8",
            "palette_format_hypothesis": "RGBA8888", "palette_offset": palette_offset,
            "palette_entries": palette_count, "pixel_offset": pixel_offset,
            "pixel_bytes": pixel_size, "flags": flags,
            "palette_sha256": hashlib.sha256(file_info[palette_offset:palette_offset + palette_size]).hexdigest(),
            "indices_sha256": hashlib.sha256(raw_indices).hexdigest(), "variants": variants,
            "status": "record structure and PSP storage codes validated against sample; nibble order and per-texture swizzle mode still require reference comparison"
        })
    manifest = {
        "source_file_info": file_info_path.name,
        "file_info_sha256": hashlib.sha256(file_info).hexdigest(),
        "relocations_sha256": hashlib.sha256(reloc_data).hexdigest(),
        "texture_count": len(records), "textures": records
    }
    (out_dir / "textures_manifest.json").write_text(json.dumps(manifest, indent=2), encoding="utf-8")
    return manifest

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--file-info", type=pathlib.Path, required=True)
    parser.add_argument("--relocations", type=pathlib.Path, required=True)
    parser.add_argument("--out", type=pathlib.Path, default=pathlib.Path("r4m_textures"))
    args = parser.parse_args()
    result = extract(args.file_info, args.relocations, args.out)
    print(json.dumps({"texture_count": result["texture_count"], "output": str(args.out)}, indent=2))

if __name__ == "__main__":
    main()
