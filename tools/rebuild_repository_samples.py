#!/usr/bin/env python3
"""Rebuild candidate assets directly from the R4 samples committed in this repository.

This path deliberately does not require a PSP ISO. It decodes the committed R4M/R4S
containers and exports inspectable candidate assets; it does not claim to reconstruct
the original game executable or gameplay.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
import struct
import sys
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.inspect_r4_archive import inspect as inspect_r4
from tools.extract_r4m_textures import extract as extract_textures
from tools.extract_r4m_scene import extract as extract_scene
from tools.analyze_r4m_scene_spatial import analyze as analyze_scene_spatial
from tools.analyze_r4m_scene_word_forensics import analyze as analyze_scene_word_forensics
from tools.analyze_r4m_scene_reference_crosscheck import analyze as analyze_scene_reference_crosscheck
from tools.extract_r4m_vertices import extract as extract_vertices
from tools.extract_r4m_materials import extract as extract_materials
from tools.extract_r4m_mesh_candidates import export as export_mesh_candidates
from tools.split_r4m_candidate_obj import split_and_convert
from tools.extract_r4s_audio import parse_r4s
from tools.validate_r4m_texture_assets import validate_manifest as validate_texture_manifest
from tools.export_r4m_textures_pica import export_manifest as export_pica_textures
from tools.build_r4m_object_texture_catalog import build as build_object_texture_catalog
from tools.build_ppmg_material_texture_map import build as build_ppmg_material_texture_map
from tools.stage_candidate_sd_package import stage as stage_candidate_sd_package
from tools.analyze_ppmg_candidates import analyze_directory as analyze_ppmg_candidates
from tools.analyze_r4s_audio_manifest import analyze_manifest as analyze_r4s_audio_manifest


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def validate_ppmg(path: Path) -> dict:
    raw = path.read_bytes()
    if len(raw) < 16 or raw[:4] != b"PPMG":
        raise ValueError(f"{path}: cabeçalho PPMG inválido")
    version, reserved, vertex_count, triangle_count = struct.unpack_from("<HHII", raw, 4)
    if version != 1 or reserved != 0:
        raise ValueError(f"{path}: versão PPMG não suportada")
    if not (3 <= vertex_count <= 4096 and 1 <= triangle_count <= 4096):
        raise ValueError(f"{path}: contagens PPMG fora dos limites")
    expected = 16 + vertex_count * 32 + triangle_count * 6
    if len(raw) != expected:
        raise ValueError(f"{path}: tamanho incorreto, esperado {expected}, recebido {len(raw)}")
    for index in range(vertex_count):
        values = struct.unpack_from("<8f", raw, 16 + index * 32)
        if not all(math.isfinite(value) for value in values):
            raise ValueError(f"{path}: float não finito no vértice {index}")
    triangle_offset = 16 + vertex_count * 32
    for index in range(triangle_count):
        indices = struct.unpack_from("<3H", raw, triangle_offset + index * 6)
        if any(value >= vertex_count for value in indices):
            raise ValueError(f"{path}: índice inválido no triângulo {index}")
    return {"file": path.name, "bytes": len(raw), "vertices": vertex_count,
            "triangles": triangle_count, "status": "PPMG_V1_STRUCTURE_VALID"}


def stage_r4s_audio_workspace(block_dir: Path, decoded_root: Path) -> Path:
    """Stage inspector outputs at the exact paths consumed by parse_r4s()."""
    required = ("file_info.bin", "audio_stream.bin")
    for name in required:
        source = block_dir / name
        if not source.is_file():
            raise FileNotFoundError(f"R4S inspector output missing: {source}")
    workspace = decoded_root / "r4s_blocks"
    workspace.mkdir(parents=True, exist_ok=True)
    for name in required:
        shutil.copyfile(block_dir / name, workspace / name)
    return workspace


def run_repository_samples(repo_root: Path, output: Path) -> dict:
    repo_root = Path(repo_root).resolve()
    output = Path(output).resolve()
    candidates = sorted(
        (p for p in repo_root.iterdir()
         if p.is_file() and p.suffix.lower() in {".r4m", ".r4s"}),
        key=lambda p: p.name.lower(),
    )
    if not candidates:
        raise FileNotFoundError(f"Nenhum arquivo R4M/R4S encontrado em {repo_root}")

    output.mkdir(parents=True, exist_ok=True)
    decoded_root = output / "decoded"
    decoded_root.mkdir(parents=True, exist_ok=True)
    archive_reports = []

    for archive in candidates:
        kind = archive.suffix.lower()
        block_dir = decoded_root / f"{archive.stem}{kind}"
        item = {"file": archive.name, "size": archive.stat().st_size,
                "sha256": sha256(archive), "container_status": "NOT_CHECKED"}
        parsed = inspect_r4(archive, block_dir)
        item.update({
            "container_status": "BIGB_VALIDATED",
            "description": parsed["header"]["description"],
            "file_info_bytes": parsed["blocks"]["file_info"]["decompressed_size"],
            "relocation_entries": parsed["blocks"]["relocations"]["entry_count"],
            "special_type_counts": parsed["blocks"]["relocations"]["special_type_counts"],
        })
        if kind == ".r4m":
            texture_dir = decoded_root / f"{archive.stem}_textures"
            texture_manifest = extract_textures(
                block_dir / "file_info.bin", block_dir / "relocations.bin", texture_dir)
            texture_validation = validate_texture_manifest(texture_dir / "textures_manifest.json")
            pica_texture_dir = decoded_root / f"{archive.stem}_pica_textures"
            pica_texture_report = export_pica_textures(
                texture_dir / "textures_manifest.json", pica_texture_dir)
            scene_dir = decoded_root / f"{archive.stem}_scene"
            scene_report = extract_scene(
                block_dir / "file_info.bin", block_dir / "relocations.bin", scene_dir)
            scene_spatial_dir = decoded_root / f"{archive.stem}_scene_spatial"
            scene_spatial_report = analyze_scene_spatial(
                scene_dir / "scene_instances.json", scene_spatial_dir)
            scene_word_forensics_dir = decoded_root / f"{archive.stem}_scene_word_forensics"
            scene_word_forensics_report = analyze_scene_word_forensics(
                scene_dir / "scene_instances.json", scene_word_forensics_dir)
            vertex_dir = decoded_root / f"{archive.stem}_vertices"
            vertex_report = extract_vertices(
                block_dir / "file_info.bin", block_dir / "relocations.bin", vertex_dir)
            material_dir = decoded_root / f"{archive.stem}_materials"
            material_report = extract_materials(
                block_dir / "file_info.bin", block_dir / "relocations.bin", material_dir)
            scene_reference_dir = decoded_root / f"{archive.stem}_scene_reference_crosscheck"
            scene_reference_report = analyze_scene_reference_crosscheck(
                scene_dir / "scene_instances.json",
                material_dir / "material_texture_map.json", scene_reference_dir)
            catalog_dir = decoded_root / f"{archive.stem}_object_texture_catalog"
            object_texture_catalog = build_object_texture_catalog(
                material_dir / "material_texture_map.json",
                texture_dir / "textures_manifest.json",
                pica_texture_dir / "pica_textures_manifest.json",
                catalog_dir,
            )
            mesh_dir = decoded_root / f"{archive.stem}_mesh_candidates"
            mesh_report = export_mesh_candidates(
                block_dir / "file_info.bin", block_dir / "relocations.bin", mesh_dir,
                material_dir / "material_texture_map.json",
                texture_dir / "textures_manifest.json", texture_dir)
            ppmg_dir = decoded_root / f"{archive.stem}_ppmg_candidates"
            conversion = split_and_convert(mesh_dir / "scene_candidate.obj", ppmg_dir)
            candidate_sd_dir = output / "sd" / "3ds" / "ben10" / "candidates"
            visual_assignments_path = candidate_sd_dir / "visual_texture_assignments.tsv"
            ppmg_material_map = build_ppmg_material_texture_map(
                ppmg_dir / "ppmg_manifest.json",
                catalog_dir / "r4m_object_texture_catalog.json",
                ppmg_dir / "ppmg_material_texture_map.json",
                visual_assignments_path,
            )
            candidate_sd_report = stage_candidate_sd_package(
                ppmg_dir, pica_texture_dir,
                ppmg_dir / "ppmg_material_texture_map.json",
                candidate_sd_dir,
            )
            geometry_report = analyze_ppmg_candidates(
                ppmg_dir, ppmg_dir / "geometry_diagnostics")
            validations = [validate_ppmg(path) for path in sorted(ppmg_dir.glob("*.ppmg"))]
            item.update({
                "texture_records": texture_manifest.get("texture_count", 0),
                "texture_png_variants_validated": texture_validation.get("png_variant_count", 0),
                "texture_validation": texture_validation.get("status"),
                "pica_texture_variants_exported": pica_texture_report.get("texture_variants_exported", 0),
                "pica_texture_status": pica_texture_report.get("status"),
                "pica_texture_output_directory": str(pica_texture_dir.relative_to(output)),
                "object_texture_pairs": object_texture_catalog.get("linked_material_texture_pairs", 0),
                "object_texture_linked_instances": object_texture_catalog.get("linked_scene_instances", 0),
                "object_texture_unresolved_instances": len(object_texture_catalog.get("unresolved_instances", [])),
                "object_texture_catalog_directory": str(catalog_dir.relative_to(output)),
                "scene_instances": scene_report.get("instance_count", 0),
                "scene_spatial_valid_coordinates": scene_spatial_report.get("valid_coordinate_count", 0),
                "scene_spatial_unique_positions": scene_spatial_report.get("unique_position_count", 0),
                "scene_spatial_duplicate_positions": len(scene_spatial_report.get("duplicate_positions", [])),
                "scene_spatial_report": str((scene_spatial_dir / "scene_spatial_diagnostics.json").relative_to(output)),
                "scene_word_forensics_profiled_instances": scene_word_forensics_report.get("profiled_instance_count", 0),
                "scene_word_forensics_report": str((scene_word_forensics_dir / "scene_instance_word_forensics.json").relative_to(output)),
                "scene_reference_matched_words": scene_reference_report.get("matched_word_occurrence_count", 0),
                "scene_reference_cross_instance_candidates": scene_reference_report.get("cross_instance_reference_candidate_count", 0),
                "scene_reference_report": str((scene_reference_dir / "scene_instance_reference_crosscheck.json").relative_to(output)),
                "candidate_vertex_streams": vertex_report.get("instance_streams_exported", 0),
                "candidate_vertices": vertex_report.get("total_candidate_vertices", 0),
                "material_instances": material_report.get("instance_count", 0),
                "linked_material_instances": material_report.get("linked_instance_count", 0),
                "candidate_mesh_objects": mesh_report.get("object_count", 0),
                "candidate_triangles_hypothesis": mesh_report.get("candidate_triangle_count", 0),
                "ppmg_converted": conversion.get("converted_count", 0),
                "ppmg_skipped": conversion.get("skipped_count", 0),
                "ppmg_objects_with_texture_candidates": ppmg_material_map.get("objects_with_texture_candidates", 0),
                "ppmg_objects_with_user_visual_confirmation": ppmg_material_map.get("objects_with_user_visual_confirmation", 0),
                "ppmg_objects_unresolved_material": ppmg_material_map.get("unresolved_object_count", 0),
                "candidate_sd_meshes": candidate_sd_report.get("mesh_count", 0),
                "candidate_sd_textures": candidate_sd_report.get("texture_count", 0),
                "candidate_sd_texture_assignments": candidate_sd_report.get("texture_assignments", 0),
                "candidate_sd_output_directory": str(candidate_sd_dir.relative_to(output)),
                "ppmg_validated": len(validations),
                "ppmg_validation": validations,
                "ppmg_geometry_analyzed": geometry_report.get("analyzed_count", 0),
                "ppmg_geometry_errors": geometry_report.get("error_count", 0),
                "ppmg_geometry_report": str((ppmg_dir / "geometry_diagnostics" / "ppmg_geometry_report.json").relative_to(output)),
                "mesh_semantics": "HYPOTHESIS_ONLY_NOT_GAME_VALIDATED",
                "output_directory": str(ppmg_dir.relative_to(output)),
            })
        elif kind == ".r4s":
            # parse_r4s currently consumes the inspector's normalized workspace
            # at <output>/r4s_blocks. Keep the archive-specific decode directory
            # intact and stage the exact files it expects.
            stage_r4s_audio_workspace(block_dir, decoded_root)
            audio_dir = decoded_root / f"{archive.stem}_audio"
            audio_report = parse_r4s(archive, audio_dir)
            audio_forensics = analyze_r4s_audio_manifest(audio_dir / "audio_manifest.json", audio_dir)
            item.update({
                "audio_payloads_extracted": audio_report.get("wave_record_count", 0),
                "audio_output_directory": str(audio_dir.relative_to(output)),
                "audio_status": audio_forensics.get("assessment", {}).get("status", "CODEC_NOT_IDENTIFIED"),
                "audio_format_groups": audio_forensics.get("groups_by_wave_format_tag", {}),
                "audio_forensics_report": str((audio_dir / "audio_codec_forensics.json").relative_to(output)),
            })
        archive_reports.append(item)

    report = {
        "schema": "ben10-repository-r4-assets-v1",
        "source": "R4M/R4S files already committed in the repository",
        "repository_root": str(repo_root),
        "archives": archive_reports,
        "result": "ASSET_EXTRACTION_COMPLETED",
        "not_implemented": [
            "PSP EBOOT/PRX MIPS-to-ARM11 translation or recompilation",
            "PSP GU command interpreter and complete PICA200 renderer",
            "verified mesh topology, skeletons, animation and collision",
            "R4S audio codec decoding and playback integration",
            "gameplay, AI, scripts, menus and original stage progression",
            "CIA/3DSX packaging of a complete playable port",
        ],
    }
    report_path = output / "repository-assets-report.json"
    report_path.write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo-root", type=Path, default=ROOT,
                        help="Pasta que contém os arquivos 11_01.r4m e 11_01.r4s")
    parser.add_argument("--output", "-o", type=Path, default=Path("Ben10_Repository_Assets"))
    args = parser.parse_args()
    report = run_repository_samples(args.repo_root, args.output)
    summary = [{
        "file": row["file"], "container_status": row["container_status"],
        "textures": row.get("texture_records"),
        "scene_instances": row.get("scene_instances"),
        "ppmg_validated": row.get("ppmg_validated"),
        "audio_payloads": row.get("audio_payloads_extracted"),
    } for row in report["archives"]]
    print(json.dumps({"archives": summary, "report": str(args.output.resolve() /
          "repository-assets-report.json")}, indent=2, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
