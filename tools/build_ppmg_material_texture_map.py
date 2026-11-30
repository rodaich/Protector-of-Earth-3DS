#!/usr/bin/env python3
"""Join PPMG material links with explicit visual confirmations made in the 3DS viewer."""
from __future__ import annotations

import argparse
import csv
import json
import re
from pathlib import Path
from typing import Optional


MATERIAL_RE = re.compile(r"^mat_([0-9a-fA-F]{8})$")
ASSIGNMENT_STATUS = "VISUAL_MATCH_CONFIRMED_BY_USER"


def read_visual_assignments(path: Optional[Path], known_meshes: set[str]) -> dict[str, dict]:
    """Read only explicit viewer confirmations; the last row for a mesh wins."""
    if path is None or not path.is_file():
        return {}
    assignments: dict[str, dict] = {}
    with path.open("r", encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream, delimiter=chr(9))
        required = {"mesh_file", "texture_file", "status"}
        if not reader.fieldnames or not required.issubset(set(reader.fieldnames)):
            raise ValueError(f"{path}: cabeçalho TSV inválido; esperado mesh_file, texture_file, status")
        for line_number, row in enumerate(reader, start=2):
            mesh = (row.get("mesh_file") or "").strip()
            texture = (row.get("texture_file") or "").strip()
            status = (row.get("status") or "").strip()
            if not mesh and not texture and not status:
                continue
            if (Path(mesh).name != mesh or "/" in mesh or chr(92) in mesh
                    or not mesh.lower().endswith(".ppmg")):
                raise ValueError(f"{path}:{line_number}: nome de malha inválido")
            if (Path(texture).name != texture or "/" in texture or chr(92) in texture
                    or not texture.lower().endswith(".pica_tex")):
                raise ValueError(f"{path}:{line_number}: nome de textura inválido")
            if mesh not in known_meshes:
                raise ValueError(f"{path}:{line_number}: malha não encontrada no manifesto: {mesh}")
            if status != ASSIGNMENT_STATUS:
                raise ValueError(f"{path}:{line_number}: confirmação visual não reconhecida")
            assignments[mesh] = {
                "texture_file": texture,
                "status": ASSIGNMENT_STATUS,
                "source": path.name,
                "line": line_number,
            }
    return assignments


def build(ppmg_manifest_path: Path, catalog_path: Path, output_path: Path,
          visual_assignments_path: Optional[Path] = None) -> dict:
    ppmg = json.loads(ppmg_manifest_path.read_text(encoding="utf-8"))
    catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
    by_material = {}
    for entry in catalog.get("entries", []):
        offset = entry.get("material_offset")
        if isinstance(offset, int):
            by_material.setdefault(offset, []).append(entry)

    known_meshes = {
        item.get("ppmg") for item in ppmg.get("objects", [])
        if isinstance(item.get("ppmg"), str)
    }
    visual_assignments = read_visual_assignments(visual_assignments_path, known_meshes)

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
        else:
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

        # This field is sourced only from the console-generated TSV. It is
        # deliberately separate from material-derived texture_candidates.
        confirmation = visual_assignments.get(item.get("ppmg"))
        if confirmation:
            row["visual_confirmation"] = confirmation
        objects.append(row)

    report = {
        "format": "r4m-ppmg-material-texture-map-v2",
        "source_ppmg_manifest": ppmg_manifest_path.name,
        "source_texture_catalog": catalog_path.name,
        "source_visual_assignments": visual_assignments_path.name if visual_assignments else None,
        "object_count": len(objects),
        "objects_with_texture_candidates": sum(
            1 for item in objects if item["texture_candidates"]),
        "unresolved_object_count": len(unresolved),
        "objects_with_user_visual_confirmation": len(visual_assignments),
        "visual_assignments": [
            {"mesh_file": mesh, **confirmation}
            for mesh, confirmation in sorted(visual_assignments.items())
        ],
        "objects": objects,
        "limitations": [
            "PPMG objects inherit the unverified triangle-strip topology hypothesis.",
            "Material IDs are joined by the exact mat_XXXXXXXX identifier preserved from the OBJ usemtl record.",
            "Texture candidates are not proof of correct visual decoding or proof that an object is the player.",
            "Visual confirmations are explicit user selections from the 3DS viewer, not automatic material inference.",
            "A visual confirmation does not validate topology, UV semantics, rigging, animation or gameplay.",
        ],
    }
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ppmg-manifest", type=Path, required=True)
    parser.add_argument("--catalog", type=Path, required=True)
    parser.add_argument("--visual-assignments", type=Path,
                        help="TSV salvo pelo visualizador 3DS (opcional)")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    report = build(args.ppmg_manifest, args.catalog, args.out, args.visual_assignments)
    print(json.dumps({
        "object_count": report["object_count"],
        "objects_with_texture_candidates": report["objects_with_texture_candidates"],
        "unresolved_object_count": report["unresolved_object_count"],
        "objects_with_user_visual_confirmation": report["objects_with_user_visual_confirmation"],
        "output": str(args.out),
    }, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
