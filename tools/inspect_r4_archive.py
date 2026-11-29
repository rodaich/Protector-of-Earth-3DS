#!/usr/bin/env python3
"""Bounded inspector for HVS Quantum3 BIGB PSP resource archives."""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
import pathlib
import struct

HEADER_SIZE = 0x198
MAX_BLOCK = 256 * 1024 * 1024
KNOWN_FOURCC = {
    "XSSR": "ReverbParam", "DSPF": "Fx", "XFXI": "FxImage",
    "AMPC": "CtrlParam", "WAVE": "Wave", "CVG1": "Wave",
    "data": "DataBank", "geom": "GeometrySet", "mstr": "WaveMemStream",
    "enva": "EnvironmentParam", "WAVS": "WaveStream", "CVGS": "WaveStream",
}
SPECIAL_TYPE_HINTS = {
    0x80000001: "Texture (reference hint)",
    0x80000021: "FacialAnimation / AMF (reference hint)",
    0x8000010A: "RTBTree node-adjust accumulator (reference hint)",
    0x8000010B: "CollisionMgrObj (reference hint)",
    0x8000010C: "StratWad Map pointer (reference hint)",
    0x8000010E: "StratWad pointer (reference hint)",
    0x80000113: "Audio resource (reference hint)",
    0x80000115: "AMPC sound-control parameter (reference hint)",
    0x80000117: "StratWad allocation size (reference hint)",
    0x80000118: "StringTable (reference hint)",
    0x8000011A: "FlashMovie (reference hint)",
    0x8000011B: "Unknown counter",
    0x8000011C: "Unknown 136-byte structure",
}


class R4FormatError(ValueError):
    pass


def u32(data, offset):
    return struct.unpack_from("<I", data, offset)[0]


def fixed_string(data):
    return data.split(b"\0", 1)[0].decode("ascii", errors="replace").strip()


def align(value, boundary):
    return (value + boundary - 1) // boundary * boundary


def decompress_hvs_lz(data, expected_size):
    if expected_size < 0 or expected_size > MAX_BLOCK:
        raise R4FormatError("decompressed block exceeds safety limit")
    out = bytearray()
    pos = 0
    counts = collections.Counter()
    while len(out) < expected_size:
        if pos >= len(data):
            raise R4FormatError("compressed stream ended before expected output size")
        command = data[pos]
        pos += 1
        if command & 0x80:
            if pos >= len(data):
                raise R4FormatError("truncated back-reference")
            temp = data[pos]
            pos += 1
            count = (temp & 0x0F) + 2
            offset = ((((command << 4) | (temp >> 4)) ^ 0x0FFF) + 2)
            if offset <= 0 or offset > len(out):
                raise R4FormatError("invalid back-reference offset")
            start = len(out) - offset
            end = start + count
            # The published reference reader copies a snapshot, not an overlapping LZ run.
            if end > len(out):
                raise R4FormatError("back-reference requires overlapping copy")
            if len(out) + count > expected_size:
                raise R4FormatError("back-reference exceeds expected output size")
            out.extend(out[start:end])
            counts["back_reference"] += 1
        elif command & 0x40:
            if pos >= len(data):
                raise R4FormatError("truncated run-length command")
            count = (command & 0x3F) + 2
            if len(out) + count > expected_size:
                raise R4FormatError("run-length command exceeds expected output size")
            out.extend(bytes([data[pos]]) * count)
            pos += 1
            counts["run_length"] += 1
        else:
            count = (command & 0x3F) + 1
            if pos + count > len(data):
                raise R4FormatError("truncated literal run")
            if len(out) + count > expected_size:
                raise R4FormatError("literal run exceeds expected output size")
            out.extend(data[pos:pos + count])
            pos += count
            counts["literal"] += 1
    return bytes(out), {
        **dict(counts), "input_bytes": len(data), "consumed_bytes": pos,
        "trailing_bytes": len(data) - pos, "output_bytes": len(out),
    }


def decode_block(stored, compressed_size, decompressed_size, label):
    if decompressed_size > MAX_BLOCK:
        raise R4FormatError(label + " decompressed block exceeds safety limit")
    if compressed_size == 0:
        if len(stored) < decompressed_size:
            raise R4FormatError(label + " raw block is truncated")
        return stored[:decompressed_size], {
            "mode": "raw", "input_bytes": decompressed_size,
            "consumed_bytes": decompressed_size, "trailing_bytes": 0,
            "output_bytes": decompressed_size,
        }
    if len(stored) < compressed_size:
        raise R4FormatError(label + " compressed block is truncated")
    decoded, stats = decompress_hvs_lz(stored[:compressed_size], decompressed_size)
    return decoded, {"mode": "hvs-lz", **stats}


def inspect(path, extract_dir=None):
    raw = path.read_bytes()
    if len(raw) < HEADER_SIZE or raw[:4] != b"BIGB":
        raise R4FormatError("missing BIGB header or file shorter than 0x198 bytes")
    h = {
        "magic": "BIGB", "data_offset": u32(raw, 4), "version": u32(raw, 8),
        "platform_flag": u32(raw, 12), "description": fixed_string(raw[0x10:0x50]),
        "author": fixed_string(raw[0x50:0x7C]), "audio_stream_size": u32(raw, 0x7C),
        "audio_file_size": u32(raw, 0x80), "file_info_decompressed_size": u32(raw, 0x84),
        "relocation_decompressed_size": u32(raw, 0x88), "file_info_compressed_size": u32(raw, 0x8C),
        "relocation_compressed_size": u32(raw, 0x90), "build_command": fixed_string(raw[0x94:0x198]),
    }
    warnings = []
    if h["version"] != 0xA3:
        warnings.append("reference notes expect version 0xA3")
    if h["platform_flag"] != 1:
        warnings.append("reference notes expect platform flag 1")
    data_offset = h["data_offset"]
    if data_offset < HEADER_SIZE or data_offset + 16 > len(raw):
        raise R4FormatError("data offset outside file or overlaps header")
    _unk0, _unk4, memory_size, compressed_end_units = struct.unpack_from("<4I", raw, data_offset)
    memory_start = compressed_end_units << 11
    fi_start = data_offset + 16
    fi_stored = h["file_info_decompressed_size"] if h["file_info_compressed_size"] == 0 else h["file_info_compressed_size"]
    rel_start = fi_start + fi_stored
    rel_stored = h["relocation_decompressed_size"] if h["relocation_compressed_size"] == 0 else h["relocation_compressed_size"]
    compressed_end = rel_start + rel_stored
    if compressed_end > len(raw) or memory_start < compressed_end or memory_start > len(raw):
        raise R4FormatError("metadata sizes or compressed-block end offset are inconsistent")
    fi, fi_stats = decode_block(raw[fi_start:rel_start], h["file_info_compressed_size"], h["file_info_decompressed_size"], "file-info")
    reloc, rel_stats = decode_block(raw[rel_start:compressed_end], h["relocation_compressed_size"], h["relocation_decompressed_size"], "relocation")
    if len(reloc) % 4:
        raise R4FormatError("relocation block is not a sequence of uint32 values")
    words = list(struct.unpack("<" + "I" * (len(reloc) // 4), reloc)) if reloc else []
    special_counts = collections.Counter("0x%08X" % x for x in words if x & 0x80000000)
    special_entries = []
    for index, value in enumerate(words):
        if value & 0x80000000:
            special_entries.append({
                "entry_index": index,
                "type": "0x%08X" % value,
                "hint": SPECIAL_TYPE_HINTS.get(value, "Unclassified special type"),
                "argument_word": ("0x%08X" % words[index + 1]) if index + 1 < len(words) else None,
            })
    riff_hits = []
    for fourcc, kind in KNOWN_FOURCC.items():
        needle = fourcc.encode("ascii")
        offset = 0
        while True:
            offset = fi.find(needle, offset)
            if offset < 0:
                break
            riff_hits.append({"offset": offset, "fourcc": fourcc, "type": kind})
            offset += 1
    riff_hits.sort(key=lambda item: item["offset"])
    mem_end = memory_start + memory_size
    audio_stream_start = align(mem_end, 0x800)
    audio_stream_end = audio_stream_start + h["audio_stream_size"]
    audio_file_start = align(audio_stream_end, 0x800)
    audio_file_end = audio_file_start + h["audio_file_size"]
    if audio_file_end > len(raw):
        raise R4FormatError("memory/audio blocks extend beyond end of file")
    report = {
        "format": "HVS-Quantum3-BIGB-candidate-v1", "file": path.name,
        "file_size": len(raw), "sha256": hashlib.sha256(raw).hexdigest(),
        "header": h, "warnings": warnings,
        "blocks": {
            "file_info": {"offset": fi_start, "stored_size": fi_stored, "decompressed_size": len(fi), "decompression": fi_stats, "sha256": hashlib.sha256(fi).hexdigest()},
            "relocations": {"offset": rel_start, "stored_size": rel_stored, "decompressed_size": len(reloc), "entry_count": len(words), "decompression": rel_stats, "sha256": hashlib.sha256(reloc).hexdigest(), "special_type_counts": dict(special_counts), "special_type_hints": {key: SPECIAL_TYPE_HINTS.get(int(key, 16), "Unclassified special type") for key in special_counts}, "special_entries": special_entries, "first_64_words": ["0x%08X" % x for x in words[:64]]},
            "memory_stream": {"offset": memory_start, "size": memory_size},
            "audio_stream": {"offset": audio_stream_start, "size": h["audio_stream_size"]},
            "audio_file": {"offset": audio_file_start, "size": h["audio_file_size"]},
        },
        "file_info_fourcc_hits": riff_hits[:4096],
        "notes": [
            "Layout and decompression commands are based on public HVS Quantum3 PSP reverse-engineering notes.",
            "This is a structural candidate, not proof every Ben 10 R4M/R4S revision uses identical semantics.",
            "Relocations are inventoried, not applied; RIFF FourCC hits are not decoded assets.",
        ],
    }
    if extract_dir is not None:
        extract_dir.mkdir(parents=True, exist_ok=True)
        (extract_dir / "file_info.bin").write_bytes(fi)
        (extract_dir / "relocations.bin").write_bytes(reloc)
        (extract_dir / "memory_stream.bin").write_bytes(raw[memory_start:mem_end])
        (extract_dir / "audio_stream.bin").write_bytes(raw[audio_stream_start:audio_stream_end])
        (extract_dir / "audio_file.bin").write_bytes(raw[audio_file_start:audio_file_end])
        report["extracted_to"] = str(extract_dir)
    return report


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=pathlib.Path)
    parser.add_argument("-o", "--output", type=pathlib.Path, default=pathlib.Path("r4_archive_report.json"))
    parser.add_argument("--extract-dir", type=pathlib.Path)
    args = parser.parse_args()
    try:
        report = inspect(args.input, args.extract_dir)
    except (OSError, R4FormatError, struct.error) as exc:
        parser.error(str(exc))
    args.output.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({
        "file": report["file"], "version": report["header"]["version"],
        "description": report["header"]["description"],
        "file_info_bytes": report["blocks"]["file_info"]["decompressed_size"],
        "relocation_entries": report["blocks"]["relocations"]["entry_count"],
        "fourcc_hits": len(report["file_info_fourcc_hits"]), "output": str(args.output),
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
