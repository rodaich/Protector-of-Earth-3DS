#!/usr/bin/env python3
"""Classify R4S WAVE metadata conservatively; never guess an unknown codec."""
from __future__ import annotations
import argparse
import json
from collections import defaultdict
from pathlib import Path

ATRAC3PLUS_GUID = "bfaa23e958cb7144a119fffa01e4ce62"


def classify_format(fmt: dict | None) -> str:
    if not fmt:
        return "MISSING_FMT_METADATA"
    tag = fmt.get("format_tag")
    guid = (fmt.get("extra_data_hex") or "").lower()
    if tag == 0x0270:
        return "ATRAC3_WAVE_FORMAT_TAG"
    if tag == 0xFFFE and guid.startswith(ATRAC3PLUS_GUID):
        return "ATRAC3PLUS_EXTENSIBLE_GUID"
    if tag == 0x0600:
        return "UNKNOWN_TAG_0x0600_NOT_STANDARD_ATRAC3"
    return f"UNKNOWN_WAVE_FORMAT_TAG_{tag!s}"


def analyze_manifest(manifest_path: Path, output_dir: Path | None = None) -> dict:
    manifest = json.loads(Path(manifest_path).read_text(encoding="utf-8"))
    groups = defaultdict(lambda: {
        "record_count": 0, "payload_bytes": 0, "sample_rates": set(),
        "channels": set(), "block_align_values": set(), "bits_per_sample": set(),
        "extra_data_hex": set(), "classification": None,
        "payloads_divisible_by_block_align": 0,
    })
    rows = []
    for record in manifest.get("records", []):
        fmt = record.get("format")
        tag = fmt.get("format_tag") if fmt else None
        group_key = str(tag if tag is not None else "missing")
        group = groups[group_key]
        group["record_count"] += 1
        size = int(record.get("stream_size", 0))
        group["payload_bytes"] += size
        classification = classify_format(fmt)
        group["classification"] = classification
        if fmt:
            for field, target in (("sample_rate", "sample_rates"),
                                  ("channels", "channels"),
                                  ("block_align", "block_align_values"),
                                  ("bits_per_sample", "bits_per_sample"),
                                  ("extra_data_hex", "extra_data_hex")):
                value = fmt.get(field)
                if value is not None:
                    group[target].add(value)
            align = fmt.get("block_align") or 0
            if isinstance(align, int) and align > 0 and size % align == 0:
                group["payloads_divisible_by_block_align"] += 1
        rows.append({
            "name": record.get("name"), "stream_size": size,
            "format_tag": tag, "classification": classification,
            "channels": fmt.get("channels") if fmt else None,
            "sample_rate": fmt.get("sample_rate") if fmt else None,
            "block_align": fmt.get("block_align") if fmt else None,
            "bits_per_sample": fmt.get("bits_per_sample") if fmt else None,
            "block_align_divisible": bool(fmt and isinstance(fmt.get("block_align"), int)
                                          and fmt["block_align"] > 0
                                          and size % fmt["block_align"] == 0),
        })
    normalized = {}
    for tag, group in groups.items():
        normalized[tag] = {
            key: (sorted(value, key=str) if isinstance(value, set) else value)
            for key, value in group.items()
        }
    report = {
        "schema": "ben10-r4s-audio-codec-forensics-v1",
        "source_manifest": Path(manifest_path).name,
        "record_count": len(rows),
        "groups_by_wave_format_tag": normalized,
        "records": rows,
        "assessment": {
            "status": "CODEC_NOT_IDENTIFIED",
            "known_reference": {
                "atrac3_wave_tag": "0x0270",
                "atrac3plus": "WAVE_FORMAT_EXTENSIBLE 0xFFFE plus ATRAC3+ SubFormat GUID",
            },
            "warning": "A payload length divisible by block_align is only a consistency clue, not proof of codec framing.",
            "tag_0x0600": "Not the standard ATRAC3 WAVE tag. Do not send it to an ATRAC3 decoder based only on this tag.",
            "playback": "No decoder or audio playback is enabled until the codec and frame layout are independently verified.",
        },
    }
    if output_dir is not None:
        output_dir = Path(output_dir)
        output_dir.mkdir(parents=True, exist_ok=True)
        (output_dir / "audio_codec_forensics.json").write_text(
            json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    report = analyze_manifest(args.manifest, args.out)
    print(json.dumps({"record_count": report["record_count"],
                      "groups": report["groups_by_wave_format_tag"],
                      "status": report["assessment"]["status"]}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
