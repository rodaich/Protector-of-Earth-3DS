#!/usr/bin/env python3
"""Compute scale-free spatial diagnostics for candidate R4M scene instances.

Coordinates are treated as signed-16 candidates only. Distances and nearest
neighbors are reported in raw candidate units, never converted to game units.
"""
from __future__ import annotations

import argparse
import json
import math
from collections import Counter, defaultdict
from pathlib import Path
from typing import Any


def analyze(scene_path: Path, output_dir: Path, neighbor_count: int = 3) -> dict[str, Any]:
    if not 1 <= neighbor_count <= 8:
        raise ValueError("neighbor_count must be between 1 and 8")
    scene = json.loads(scene_path.read_text(encoding="utf-8"))
    instances = scene.get("instances")
    if not isinstance(instances, list):
        raise ValueError("scene report must contain an instances array")

    valid = []
    rejected = []
    for index, item in enumerate(instances):
        pos = item.get("position_s16_candidate")
        if (not isinstance(pos, list) or len(pos) != 3 or
                any(not isinstance(v, int) or isinstance(v, bool) or not -32768 <= v <= 32767
                    for v in pos)):
            rejected.append({"index": index, "name": item.get("name"),
                             "reason": "invalid signed-16 candidate XYZ"})
            continue
        valid.append({
            "index": index,
            "name": str(item.get("name") or "unnamed"),
            "instance_offset": item.get("instance_offset"),
            "object_offset": item.get("object_offset"),
            "xyz": pos,
            "sign_extended": bool(item.get("position_words_sign_extended_s16")),
        })

    axis_stats = {}
    for axis, axis_name in enumerate(("x", "y", "z")):
        values = [row["xyz"][axis] for row in valid]
        axis_stats[axis_name] = {
            "min": min(values) if values else None,
            "max": max(values) if values else None,
            "range": max(values) - min(values) if values else None,
            "unique_values": len(set(values)),
            "zero_count": sum(value == 0 for value in values),
            "negative_count": sum(value < 0 for value in values),
            "positive_count": sum(value > 0 for value in values),
        }

    positions = Counter(tuple(row["xyz"]) for row in valid)
    duplicate_positions = [
        {"xyz": list(xyz), "count": count}
        for xyz, count in sorted(positions.items(), key=lambda pair: (-pair[1], pair[0]))
        if count > 1
    ]
    name_counts = Counter(row["name"] for row in valid)

    neighbors = []
    for source in valid:
        ranked = []
        for target in valid:
            if source["index"] == target["index"]:
                continue
            dx = source["xyz"][0] - target["xyz"][0]
            dy = source["xyz"][1] - target["xyz"][1]
            dz = source["xyz"][2] - target["xyz"][2]
            squared = dx * dx + dy * dy + dz * dz
            ranked.append((squared, target["index"], target))
        ranked.sort(key=lambda item: (item[0], item[1]))
        neighbors.append({
            "instance_index": source["index"],
            "name": source["name"],
            "xyz": source["xyz"],
            "nearest": [{
                "instance_index": target["index"],
                "name": target["name"],
                "xyz": target["xyz"],
                "distance_raw_units": round(math.sqrt(squared), 6),
                "distance_squared": squared,
            } for squared, _, target in ranked[:neighbor_count]],
        })

    report = {
        "format": "ben10-r4m-scene-spatial-diagnostics-v1",
        "source_scene_report": scene_path.name,
        "coordinate_interpretation": "signed-16 candidate fields; raw units only",
        "input_instance_count": len(instances),
        "valid_coordinate_count": len(valid),
        "rejected_coordinate_count": len(rejected),
        "sign_extended_s16_count": sum(row["sign_extended"] for row in valid),
        "axis_statistics": axis_stats,
        "unique_position_count": len(positions),
        "duplicate_positions": duplicate_positions,
        "object_name_counts": dict(sorted(name_counts.items())),
        "nearest_neighbors": neighbors,
        "rejected_instances": rejected,
        "limitations": [
            "The three fields are candidate signed-16 coordinates, not a decoded transform.",
            "Units, axis orientation, handedness, origin, scale and parent transforms are unknown.",
            "Euclidean distances are computed only in raw candidate integer units.",
            "Nearest-neighbor proximity does not prove scene hierarchy, collision or gameplay role.",
            "No player, terrain, camera or stage object is inferred from position alone.",
        ],
    }
    output_dir.mkdir(parents=True, exist_ok=True)
    (output_dir / "scene_spatial_diagnostics.json").write_text(
        json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--scene", type=Path, required=True)
    parser.add_argument("--out", type=Path, default=Path("r4m_scene_spatial"))
    parser.add_argument("--neighbors", type=int, default=3)
    args = parser.parse_args()
    result = analyze(args.scene, args.out, args.neighbors)
    print(json.dumps({
        "instances": result["input_instance_count"],
        "valid_coordinates": result["valid_coordinate_count"],
        "unique_positions": result["unique_position_count"],
        "duplicate_positions": len(result["duplicate_positions"]),
        "output": str(args.out / "scene_spatial_diagnostics.json"),
    }, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
