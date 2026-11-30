#!/usr/bin/env python3
"""Profile every 32-bit word in observed 0x30-byte R4M scene records.

This is a forensic statistics tool, not a structure decoder. It reports integer
and IEEE-754 interpretations side by side and never labels a field as a pointer,
transform, rotation, scale, or hierarchy link.
"""
from __future__ import annotations

import argparse
import json
import math
import struct
from collections import Counter
from pathlib import Path
from typing import Any


def analyze(scene_path: Path, output_dir: Path) -> dict[str, Any]:
    scene = json.loads(scene_path.read_text(encoding="utf-8"))
    instances = scene.get("instances")
    if not isinstance(instances, list):
        raise ValueError("scene report must contain an instances array")
    expected_words = scene.get("instance_record_bytes", 0x30) // 4
    rows = []
    rejected = []
    for index, item in enumerate(instances):
        raw_words = item.get("instance_record_words")
        if not isinstance(raw_words, list) or len(raw_words) != expected_words:
            rejected.append({"index": index, "name": item.get("name"),
                             "reason": "missing or malformed instance_record_words"})
            continue
        try:
            words = [int(value, 16) if isinstance(value, str) else int(value)
                     for value in raw_words]
        except (TypeError, ValueError):
            rejected.append({"index": index, "name": item.get("name"),
                             "reason": "non-integer raw word"})
            continue
        if any(value < 0 or value > 0xffffffff for value in words):
            rejected.append({"index": index, "name": item.get("name"),
                             "reason": "word outside uint32"})
            continue
        rows.append((index, item, words))

    profiles = []
    for word_index in range(expected_words):
        values = [words[word_index] for _, _, words in rows]
        floats = [struct.unpack("<f", struct.pack("<I", value))[0] for value in values]
        finite = [value for value in floats if math.isfinite(value)]
        plausible = [value for value in finite if abs(value) <= 1000000.0]
        signed = [value - 0x100000000 if value & 0x80000000 else value
                  for value in values]
        aligned_4 = sum(value % 4 == 0 for value in values)
        in_file = [value for value in values
                   if value < int(scene.get("file_info_bytes", 0))]
        profiles.append({
            "word_index": word_index,
            "byte_offset": word_index * 4,
            "sample_count": len(values),
            "uint32_unique_count": len(set(values)),
            "uint32_zero_count": sum(value == 0 for value in values),
            "uint32_min": min(values) if values else None,
            "uint32_max": max(values) if values else None,
            "int32_min": min(signed) if signed else None,
            "int32_max": max(signed) if signed else None,
            "aligned_to_4_count": aligned_4,
            "values_below_file_size_count": len(in_file),
            "float_finite_count": len(finite),
            "float_finite_fraction": round(len(finite) / len(values), 6) if values else 0.0,
            "float_abs_le_1e6_count": len(plausible),
            "float_abs_le_1e6_min": min(plausible) if plausible else None,
            "float_abs_le_1e6_max": max(plausible) if plausible else None,
            "float_interpretation_note": "statistical candidate only; not a decoded semantic field",
            "common_uint32_values": [
                {"hex": f"0x{value:08X}", "count": count}
                for value, count in Counter(values).most_common(5)
            ],
        })

    report = {
        "format": "ben10-r4m-instance-word-forensics-v1",
        "source_scene_report": scene_path.name,
        "input_instance_count": len(instances),
        "profiled_instance_count": len(rows),
        "rejected_instance_count": len(rejected),
        "record_bytes": expected_words * 4,
        "word_profiles": profiles,
        "rejected_instances": rejected,
        "limitations": [
            "IEEE-754 values are reinterpretations of raw uint32 words, not evidence of float fields.",
            "Values below file size are not proven pointers; offsets, IDs and scalar values can overlap this range.",
            "Alignment and repetition are descriptive statistics only.",
            "No transform, quaternion, matrix, parent-child relation, mesh pointer or gameplay role is decoded.",
            "A semantic field requires corroboration from multiple independent records and referenced structures.",
        ],
    }
    output_dir.mkdir(parents=True, exist_ok=True)
    (output_dir / "scene_instance_word_forensics.json").write_text(
        json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--scene", type=Path, required=True)
    parser.add_argument("--out", type=Path, default=Path("r4m_scene_word_forensics"))
    args = parser.parse_args()
    result = analyze(args.scene, args.out)
    print(json.dumps({
        "instances": result["profiled_instance_count"],
        "word_fields": len(result["word_profiles"]),
        "rejected": result["rejected_instance_count"],
        "output": str(args.out / "scene_instance_word_forensics.json"),
    }, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
