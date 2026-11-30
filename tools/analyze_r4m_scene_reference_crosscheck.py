#!/usr/bin/env python3
"""Cross-correlate raw R4M instance words with independently extracted offsets.

Exact matches are evidence of a structural relationship, not proof of pointer
semantics. The report distinguishes self references, cross-instance references,
and known object/mesh/material/texture offsets.
"""
from __future__ import annotations

import argparse
import json
from collections import Counter, defaultdict
from pathlib import Path
from typing import Any


def _offset(value: Any) -> int | None:
    if isinstance(value, int) and not isinstance(value, bool) and value >= 0:
        return value
    if isinstance(value, str):
        try:
            parsed = int(value, 0)
            return parsed if parsed >= 0 else None
        except ValueError:
            return None
    return None


def analyze(scene_path: Path, material_path: Path, output_dir: Path) -> dict[str, Any]:
    scene = json.loads(scene_path.read_text(encoding="utf-8"))
    materials = json.loads(material_path.read_text(encoding="utf-8"))
    instances = scene.get("instances")
    material_rows = materials.get("instances")
    if not isinstance(instances, list) or not isinstance(material_rows, list):
        raise ValueError("scene and material reports must contain instances arrays")

    refs: dict[int, set[str]] = defaultdict(set)
    ref_sources: dict[int, list[dict[str, Any]]] = defaultdict(list)

    def add(value: Any, kind: str, source: dict[str, Any]) -> None:
        parsed = _offset(value)
        if parsed is None:
            return
        refs[parsed].add(kind)
        ref_sources[parsed].append(source)

    instance_offsets = set()
    object_offsets = set()
    for index, row in enumerate(instances):
        if not isinstance(row, dict):
            continue
        instance = _offset(row.get("instance_offset"))
        obj = _offset(row.get("object_offset"))
        if instance is not None:
            instance_offsets.add(instance)
            add(instance, "instance_record", {"instance_index": index, "name": row.get("name")})
        if obj is not None:
            object_offsets.add(obj)
            add(obj, "object_descriptor", {"instance_index": index, "name": row.get("name")})

    for index, row in enumerate(material_rows):
        if not isinstance(row, dict):
            continue
        for field, kind in (
            ("object_offset", "object_descriptor"),
            ("mesh_header_offset", "mesh_header"),
            ("material_offset", "material_record"),
            ("texture_wrapper_offset", "texture_wrapper"),
            ("texture_offset", "texture_record"),
        ):
            add(row.get(field), kind, {
                "material_row": index, "name": row.get("name"),
                "instance_offset": row.get("instance_offset"),
            })

    profiles: dict[int, Counter] = defaultdict(Counter)
    occurrences = []
    malformed = []
    record_bytes = int(scene.get("instance_record_bytes", 0x30))
    expected_words = record_bytes // 4
    for index, row in enumerate(instances):
        if not isinstance(row, dict):
            malformed.append({"index": index, "reason": "instance is not an object"})
            continue
        raw = row.get("instance_record_words")
        if not isinstance(raw, list) or len(raw) != expected_words:
            malformed.append({"index": index, "reason": "missing or malformed raw words"})
            continue
        for word_index, raw_value in enumerate(raw):
            try:
                value = int(raw_value, 16) if isinstance(raw_value, str) else int(raw_value)
            except (TypeError, ValueError):
                malformed.append({"index": index, "word_index": word_index,
                                  "reason": "invalid word"})
                continue
            if value < 0 or value > 0xffffffff:
                malformed.append({"index": index, "word_index": word_index,
                                  "reason": "word outside uint32"})
                continue
            kinds = sorted(refs.get(value, set()))
            if not kinds:
                continue
            profiles[word_index][",".join(kinds)] += 1
            occurrences.append({
                "instance_index": index,
                "instance_name": row.get("name"),
                "instance_offset": row.get("instance_offset"),
                "word_index": word_index,
                "byte_offset": word_index * 4,
                "raw_value": f"0x{value:08X}",
                "matched_reference_kinds": kinds,
                "reference_occurrence_count": len(ref_sources[value]),
                "is_self_instance_offset": value == _offset(row.get("instance_offset")),
                "is_self_object_offset": value == _offset(row.get("object_offset")),
                "reference_examples": ref_sources[value][:8],
            })

    cross_instance = [entry for entry in occurrences
                      if "instance_record" in entry["matched_reference_kinds"]
                      and not entry["is_self_instance_offset"]]
    field_evidence = []
    for word_index in range(expected_words):
        values = []
        for row in instances:
            raw = row.get("instance_record_words") if isinstance(row, dict) else None
            if isinstance(raw, list) and len(raw) == expected_words:
                try:
                    value = int(raw[word_index], 16) if isinstance(raw[word_index], str) else int(raw[word_index])
                    if 0 <= value <= 0xffffffff:
                        values.append(value)
                except (TypeError, ValueError):
                    pass
        matched = [entry for entry in occurrences if entry["word_index"] == word_index]
        self_object_matches = sum(entry["is_self_object_offset"] for entry in matched)
        field_evidence.append({
            "word_index": word_index,
            "byte_offset": word_index * 4,
            "sample_count": len(values),
            "nonzero_count": sum(value != 0 for value in values),
            "unique_value_count": len(set(values)),
            "known_offset_match_count": len(matched),
            "self_object_descriptor_match_count": self_object_matches,
            "cross_instance_record_match_count": sum(
                "instance_record" in entry["matched_reference_kinds"]
                and not entry["is_self_instance_offset"] for entry in matched),
            "common_values": [
                {"hex": f"0x{value:08X}", "count": count}
                for value, count in Counter(values).most_common(5)
            ],
            "assessment": (
                "OBJECT_DESCRIPTOR_REFERENCE_CONFIRMED_IN_SAMPLE"
                if word_index == 11 and len(values) > 0
                   and self_object_matches == len(values)
                else "OPAQUE_FIELD_NO_SEMANTICS_ASSIGNED"
            ),
        })
    sign_extended = sum(bool(row.get("position_words_sign_extended_s16"))
                        for row in instances if isinstance(row, dict))
    report = {
        "format": "ben10-r4m-instance-reference-crosscheck-v1",
        "scene_instance_count": len(instances),
        "material_instance_count": len(material_rows),
        "known_reference_value_count": len(refs),
        "known_reference_kind_counts": {
            kind: sum(kind in kinds for kinds in refs.values())
            for kind in sorted({kind for kinds in refs.values() for kind in kinds})
        },
        "matched_word_occurrence_count": len(occurrences),
        "cross_instance_reference_candidate_count": len(cross_instance),
        "word_offset_match_profiles": [
            {"word_index": word_index, "byte_offset": word_index * 4,
             "match_kinds": dict(sorted(counter.items())),
             "matched_occurrence_count": sum(counter.values())}
            for word_index, counter in sorted(profiles.items())
        ],
        "matched_occurrences": occurrences,
        "field_evidence": field_evidence,
        "position_triplet_evidence": {
            "byte_offsets": [0x20, 0x24, 0x28],
            "records_with_all_three_sign_extended_s16_candidates": sign_extended,
            "record_count": len(instances),
            "assessment": "SIGNED_16_COORDINATE_CANDIDATE_ONLY_SCALE_AXES_AND_TRANSFORM_ORDER_UNKNOWN",
        },
        "malformed_records": malformed,
        "interpretation": [
            "An exact match to an independently extracted offset is a cross-reference candidate.",
            "Repeated matches may reflect shared object/material references rather than parent-child links.",
            "The word at byte offset 0x2C is classified as the object-descriptor reference only because every sample record matches its independently extracted own object offset.",
            "Words at byte offsets 0x20, 0x24 and 0x28 remain signed-16 coordinate candidates; axes, units, scale and local/world semantics are unknown.",
            "No other word is promoted to a parent, transform, or runtime pointer without independent structural validation.",
        ],
    }
    output_dir.mkdir(parents=True, exist_ok=True)
    (output_dir / "scene_instance_reference_crosscheck.json").write_text(
        json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--scene", type=Path, required=True)
    parser.add_argument("--materials", type=Path, required=True)
    parser.add_argument("--out", type=Path, default=Path("r4m_scene_reference_crosscheck"))
    args = parser.parse_args()
    report = analyze(args.scene, args.materials, args.out)
    print(json.dumps({
        "matched_words": report["matched_word_occurrence_count"],
        "cross_instance_candidates": report["cross_instance_reference_candidate_count"],
        "output": str(args.out / "scene_instance_reference_crosscheck.json"),
    }, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
