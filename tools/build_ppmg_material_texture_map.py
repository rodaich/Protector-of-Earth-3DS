#!/usr/bin/env python3
"""Join per-object PPMG outputs to sample-derived R4M material/texture links."""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


MATERIAL_RE = re.compile(r"^mat_([0-9a-fA-F]{8})$")


def build(ppmg_manifest_path: Path, catalog_path: Path, output_path: Path) -> dict:
    ppmg = json.loads(ppmg_manifest_path.read_text(encoding="utf-8"))
    catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
    by_material = {}
    for entry in catalog.get("entries", []):
        offset = entry.get("material_offset")
        if isinstance(offset, int):
            by_material.setdefault(offset, []).append(entry)

    objects = []
    unresolved = []
    for item in ppmg.get("objects", []):
        material_name = item.get("material")
        match = MATERIAL_RE.fullmatch(material_name or "")
        if not match:
            row = {
                "object_name": item.get("name"),
                "ppmg": item.get("ppmg"),
                "material": material_name,
                "status": "missing or unrecognized material ID",
                "texture_candidates": [],
            }
            unresolved.append(row)
            objects.append(row)
            continue
        material_offset = int(match.group(1), 16)
        candidates = by_material.get(material_offset, [])
        texture_candidates = [{
            "texture_index": entry.get("texture_index"),
            "texture_offset": entry.get("texture_offset"),
            "width": entry.get("width"),
            "height": entry.get("height"),
            "source_variants": entry.get("source_variants", []),
        } for entry in candidates]
        row = {
            "object_name": item.get("name"),
            "ppmg": item.get("ppmg"),
            "source_obj": item.get("source_obj"),
            "material": material_name,
            "material_offset": material_offset,
            "status": "material linked to texture candidates" if texture_candidates else "material absent from texture catalog",
            "texture_candidates": texture_candidates,
        }
        if not texture_candidates:
            unresolved.append(row)
        objects.append(row)

    report = {
        "format": "r4m-ppmg-material-texture-map-v1",
        "source_ppmg_manifest": ppmg_manifest_path.name,
        "source_texture_catalog": catalog_path.name,
        "object_count": len(objects),
        "objects_with_texture_candidates": sum(
            1 for item in objects if item["texture_candidates"]),
        "unresolved_object_count": len(unresolved),
        "objects": objects,
        "limitations": [
            "PPMG objects inherit the unverified triangle-strip topology hypothesis.",
            "Material IDs are joined by the exact mat_XXXXXXXX identifier preserved from the OBJ usemtl record.",
            "Texture candidates are not proof of correct visual decoding or proof that an object is the player.",
        ],
    }
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ppmg-manifest", type=Path, required=True)
    parser.add_argument("--catalog", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    report = build(args.ppmg_manifest, args.catalog, args.out)
    print(json.dumps({
        "object_count": report["object_count"],
        "objects_with_texture_candidates": report["objects_with_texture_candidates"],
        "unresolved_object_count": report["unresolved_object_count"],
        "output": str(args.out),
    }, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
