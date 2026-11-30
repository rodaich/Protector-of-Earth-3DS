#!/usr/bin/env python3
"""Stage reconstructed mesh/texture candidates and preserve explicit viewer matches.

No texture is assigned automatically. Only rows imported from the 3DS viewer's
visual_texture_assignments.tsv are written as confirmed in assets.tsv.
"""
from __future__ import annotations
import argparse
import json
import shutil
from pathlib import Path


def stage(ppmg_dir: Path, pica_dir: Path, mapping_path: Path, output: Path) -> dict:
    ppmg = json.loads((ppmg_dir / "ppmg_manifest.json").read_text(encoding="utf-8"))
    mapping = json.loads(mapping_path.read_text(encoding="utf-8"))
    output = output.resolve()
    mesh_out = output / "meshes"
    tex_out = output / "textures"
    mesh_out.mkdir(parents=True, exist_ok=True)
    tex_out.mkdir(parents=True, exist_ok=True)

    confirmed_by_mesh = {
        item.get("ppmg"): item["visual_confirmation"]
        for item in mapping.get("objects", [])
        if isinstance(item.get("ppmg"), str) and
        isinstance(item.get("visual_confirmation"), dict)
    }

    copied_meshes = []
    mesh_rows = []
    for obj in ppmg.get("objects", []):
        if obj.get("status") != "converted":
            continue
        name = obj.get("ppmg")
        if not isinstance(name, str) or Path(name).name != name or chr(92) in name:
            raise ValueError("unsafe PPMG filename in manifest")
        src = ppmg_dir / name
        if not src.is_file() or src.is_symlink():
            raise FileNotFoundError(src)
        shutil.copy2(src, mesh_out / name)
        copied_meshes.append(name)
        mesh_rows.append((name, obj.get("material") or "-"))

    copied_textures = []
    pica_manifest = pica_dir / "pica_textures_manifest.json"
    pica = json.loads(pica_manifest.read_text(encoding="utf-8"))
    for item in pica.get("textures", []):
        name = item.get("output")
        if not isinstance(name, str) or Path(name).name != name or chr(92) in name:
            raise ValueError("unsafe PICA texture filename in manifest")
        src = pica_dir / name
        if not src.is_file() or src.is_symlink():
            raise FileNotFoundError(src)
        shutil.copy2(src, tex_out / name)
        copied_textures.append(name)

    rows = ["# mesh_file" + chr(9) + "texture_file" + chr(9) + "material_id" + chr(9) + "assignment_status"]
    confirmed_count = 0
    for name, material in mesh_rows:
        confirmation = confirmed_by_mesh.get(name)
        if confirmation:
            texture = confirmation.get("texture_file")
            if texture not in copied_textures:
                raise ValueError(f"confirmed texture not present in PICA manifest: {texture}")
            status = "VISUAL_MATCH_CONFIRMED_BY_USER"
            texture_path = f"textures/{texture}"
            confirmed_count += 1
        else:
            status = "UNASSIGNED_VISUAL_CHECK_REQUIRED"
            texture_path = "-"
        rows.append(chr(9).join((f"meshes/{name}", texture_path, material, status)))

    (output / "assets.tsv").write_text(chr(10).join(rows) + chr(10), encoding="utf-8")
    readme_lines = [
        "Ben 10 3DS candidate assets",
        "Copy this directory to SD:/3ds/ben10/candidates/ for inspection.",
        "meshes/ contains PPMG v1 candidate meshes. textures/ contains P2TX v1 candidates.",
        "On the 3DS test harness title screen, press SELECT to open the mesh viewer.",
        "D-Pad left/right selects a mesh; X/Y selects a texture; A appends a manual visual match to visual_texture_assignments.tsv; Circle Pad rotates; L/R zoom; B exits.",
        "Texture selection is manual and does not establish a verified material assignment.",
        "After confirming matches, copy visual_texture_assignments.tsv from this folder back into the same output folder before rerunning rebuild_repository_samples.py.",
        "The rebuild imports only rows marked VISUAL_MATCH_CONFIRMED_BY_USER and keeps them separate from material-derived candidates.",
        "assets.tsv marks only these explicit user confirmations; all other assignments remain blank.",
        "Do not rename or assign textures as the player until the object/material is visually verified.",
        "Mesh topology, coordinate system, texture decoding and UV interpretation remain experimental.",
    ]
    (output / "ASSET_TESTING_README.txt").write_text(
        chr(10).join(readme_lines) + chr(10), encoding="utf-8")
    report = {
        "format": "ben10-3ds-candidate-sd-package-v1",
        "output": str(output),
        "mesh_count": len(copied_meshes),
        "texture_count": len(copied_textures),
        "mesh_files": copied_meshes,
        "texture_files": copied_textures,
        "texture_assignments": confirmed_count,
        "assignment_policy": "only explicit manual visual confirmations; no guessed player material",
        "mapping_objects_with_texture_candidates": mapping.get("objects_with_texture_candidates", 0),
        "user_visual_confirmations": confirmed_count,
    }
    (output / "candidate_package_manifest.json").write_text(
        json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    return report


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--ppmg-dir", type=Path, required=True)
    ap.add_argument("--pica-dir", type=Path, required=True)
    ap.add_argument("--mapping", type=Path, required=True)
    ap.add_argument("--out", type=Path, default=Path("Ben10_3DS_Candidate_SD/3ds/ben10/candidates"))
    a = ap.parse_args()
    r = stage(a.ppmg_dir, a.pica_dir, a.mapping, a.out)
    print(json.dumps({k: r[k] for k in (
        "mesh_count", "texture_count", "texture_assignments", "user_visual_confirmations", "output"
    )}, indent=2))


if __name__ == "__main__":
    main()
