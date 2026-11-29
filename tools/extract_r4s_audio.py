#!/usr/bin/env python3
"""Extract raw audio streams referenced by WAVE records in an HVS BIGB R4S file.

The extracted payloads are kept as raw binary. The codec is not guessed and no
WAV wrapper is generated until the PSP codec parameters are independently
identified.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import re
import struct
from pathlib import Path

def read_chunks(data: bytes, start: int, end: int):
    chunks = {}
    pos = start
    while pos + 8 <= end:
        tag = data[pos:pos+4].decode("ascii", "replace")
        size = struct.unpack_from("<I", data, pos+4)[0]
        payload = pos + 8
        finish = payload + size
        if finish > end:
            raise ValueError(f"chunk {tag!r} at {pos:#x} exceeds RIFF boundary")
        chunks.setdefault(tag, []).append(data[payload:finish])
        pos = finish + (size & 1)
    return chunks

def parse_r4s(path: Path, out: Path):
    raw = path.read_bytes()
    if len(raw) < 0x198 or raw[:4] != b"BIGB":
        raise ValueError("not a BIGB archive")
    u32 = lambda off: struct.unpack_from("<I", raw, off)[0]
    if u32(8) != 0xA3:
        raise ValueError(f"unexpected BIGB version {u32(8):#x}")
    data_offset = u32(4)
    fi_dec, rel_dec = u32(0x84), u32(0x88)
    fi_comp, rel_comp = u32(0x8C), u32(0x90)
    fi_stored = fi_dec if fi_comp == 0 else fi_comp
    rel_stored = rel_dec if rel_comp == 0 else rel_comp
    # The authoritative decompressor output is supplied by the BIGB inspector.
    fi_path = out.parent / "r4s_blocks" / "file_info.bin"
    stream_path = out.parent / "r4s_blocks" / "audio_stream.bin"
    if not fi_path.exists() or not stream_path.exists():
        raise ValueError("missing decompressed file_info.bin/audio_stream.bin; run inspect_r4_archive.py first")
    fi = fi_path.read_bytes()
    audio = stream_path.read_bytes()
    records = []
    cursor = 0
    out.mkdir(parents=True, exist_ok=True)
    while cursor + 12 <= len(fi):
        if fi[cursor:cursor+4] != b"RIFF":
            cursor += 1
            continue
        riff_size = struct.unpack_from("<I", fi, cursor+4)[0]
        riff_end = cursor + 8 + riff_size
        if riff_size < 4 or riff_end > len(fi):
            cursor += 1
            continue
        form = fi[cursor+8:cursor+12]
        if form == b"WAVE":
            chunks = read_chunks(fi, cursor+12, riff_end)
            def first(tag):
                vals = chunks.get(tag, [])
                return vals[0] if vals else None
            name_raw = first("name") or b""
            name = name_raw.split(b"\0",1)[0].decode("utf-8","replace") or f"wave_{len(records):03d}"
            fmt = first("fmt ")
            fact = first("fact")
            strm = first("strm")
            guid = first("guid")
            if fmt and len(fmt) >= 18:
                tag, channels, rate, avg, align, bits, extra = struct.unpack_from("<HHIIHHH", fmt, 0)
                fmt_info = {"format_tag":tag, "format_tag_hex":f"0x{tag:04X}",
                    "channels":channels,"sample_rate":rate,"average_bytes_per_second":avg,
                    "block_align":align,"bits_per_sample":bits,"extra_size":extra,
                    "extra_data_hex":fmt[18:].hex()}
            else:
                fmt_info = None
            if strm and len(strm) >= 8:
                stream_offset, stream_size = struct.unpack_from("<II", strm, 0)
                if stream_offset + stream_size > len(audio):
                    raise ValueError(f"{name}: stream range {stream_offset}+{stream_size} exceeds audio block {len(audio)}")
                payload = audio[stream_offset:stream_offset+stream_size]
                safe = re.sub(r"[^A-Za-z0-9_.-]+", "_", name).strip("._") or f"wave_{len(records):03d}"
                filename = f"{len(records):03d}_{safe}.bin"
                (out / filename).write_bytes(payload)
                records.append({
                    "name":name,"riff_file_info_offset":cursor,"riff_size":riff_size,
                    "stream_offset":stream_offset,"stream_size":stream_size,
                    "raw_payload":filename,"payload_sha256":hashlib.sha256(payload).hexdigest(),
                    "format":fmt_info,
                    "fact_sample_count":struct.unpack_from("<I",fact,0)[0] if fact and len(fact)>=4 else None,
                    "guid_hex":guid.hex() if guid else None,
                })
        cursor = riff_end
    manifest = {
        "source_file":path.name,"source_size":len(raw),
        "source_sha256":hashlib.sha256(raw).hexdigest(),
        "audio_stream_bytes":len(audio),"wave_record_count":len(records),
        "extracted_payload_bytes":sum(x["stream_size"] for x in records),
        "records":records,
        "limitations":[
            "Payloads are extracted as raw streams, not decoded audio.",
            "The 0x0600 format tag is recorded verbatim; codec identity is not assumed.",
            "The extracted data is not wrapped in WAV/AT3 because the codec and framing have not been validated."
        ]
    }
    (out/"audio_manifest.json").write_text(json.dumps(manifest,indent=2,ensure_ascii=False),encoding="utf-8")
    print(json.dumps({k:manifest[k] for k in ("source_file","wave_record_count","audio_stream_bytes","extracted_payload_bytes")},indent=2))
    return manifest

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("input",type=Path)
    ap.add_argument("--out",type=Path,default=Path("r4s_audio"))
    args=ap.parse_args()
    parse_r4s(args.input,args.out)

if __name__=="__main__":
    main()
