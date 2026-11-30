#!/usr/bin/env python3
"""Measure PPMG v1 candidate geometry without assigning semantic roles.

Bounds, UV coverage, normal quality and triangle degeneracy can prioritize
visual inspection but cannot identify the player or prove source topology.
"""
from __future__ import annotations
import argparse
import csv
import json
import math
import struct
from pathlib import Path


def analyze_ppmg(path: Path) -> dict:
    raw = Path(path).read_bytes()
    if len(raw) < 16 or raw[:4] != b"PPMG":
        raise ValueError(f"{path}: invalid PPMG header")
    version, reserved, nv, nt = struct.unpack_from("<HHII", raw, 4)
    if version != 1 or reserved != 0 or not (3 <= nv <= 4096 and 1 <= nt <= 4096):
        raise ValueError(f"{path}: unsupported PPMG v1 header/counts")
    expected = 16 + nv * 32 + nt * 6
    if len(raw) != expected:
        raise ValueError(f"{path}: expected {expected} bytes, got {len(raw)}")
    vertices = []
    for i in range(nv):
        values = struct.unpack_from("<8f", raw, 16 + i * 32)
        if not all(math.isfinite(v) for v in values):
            raise ValueError(f"{path}: non-finite vertex value at {i}")
        vertices.append(values)
    tri_off = 16 + nv * 32
    triangles = [struct.unpack_from("<3H", raw, tri_off + i * 6) for i in range(nt)]
    if any(index >= nv for tri in triangles for index in tri):
        raise ValueError(f"{path}: triangle index out of range")

    mins = [min(v[k] for v in vertices) for k in range(3)]
    maxs = [max(v[k] for v in vertices) for k in range(3)]
    extents = [maxs[k] - mins[k] for k in range(3)]
    center = [(maxs[k] + mins[k]) * 0.5 for k in range(3)]
    uv_min = [min(v[6 + k] for v in vertices) for k in range(2)]
    uv_max = [max(v[6 + k] for v in vertices) for k in range(2)]
    normal_lengths = [math.sqrt(sum(v[3 + k] ** 2 for k in range(3))) for v in vertices]
    zero_normals = sum(length < 1e-8 for length in normal_lengths)
    referenced = {index for tri in triangles for index in tri}
    repeated_index = 0
    degenerate_area = 0
    for a, b, c in triangles:
        if len({a, b, c}) != 3:
            repeated_index += 1
            continue
        pa, pb, pc = (vertices[index][:3] for index in (a, b, c))
        ab = [pb[k] - pa[k] for k in range(3)]
        ac = [pc[k] - pa[k] for k in range(3)]
        cross = [ab[1]*ac[2]-ab[2]*ac[1],
                 ab[2]*ac[0]-ab[0]*ac[2],
                 ab[0]*ac[1]-ab[1]*ac[0]]
        if sum(x*x for x in cross) < 1e-16:
            degenerate_area += 1
    return {
        "file": Path(path).name, "bytes": len(raw), "vertices": nv, "triangles": nt,
        "bounds_min": mins, "bounds_max": maxs, "extents": extents, "bounds_center": center,
        "uv_min": uv_min, "uv_max": uv_max,
        "normal_length_min": min(normal_lengths), "normal_length_max": max(normal_lengths),
        "normal_length_average": sum(normal_lengths) / len(normal_lengths),
        "zero_normals": zero_normals, "referenced_vertices": len(referenced),
        "unreferenced_vertices": nv - len(referenced),
        "triangles_repeated_indices": repeated_index,
        "triangles_zero_area": degenerate_area,
        "candidate_role": "UNKNOWN_REQUIRES_VISUAL_INSPECTION",
        "interpretation": "DIAGNOSTIC_ONLY_TOPOLOGY_AND_SEMANTICS_UNVERIFIED",
    }



def write_wireframe_contact_sheet(source: Path, results: list[dict], destination: Path) -> None:
    """Write a dependency-free SVG overview; this is a diagnostic projection."""
    cell_w, cell_h, columns = 190, 170, 6
    rows = max(1, (len(results) + columns - 1) // columns)
    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{cell_w*columns}" '
             f'height="{cell_h*rows}" viewBox="0 0 {cell_w*columns} {cell_h*rows}">',
             '<rect width="100%" height="100%" fill="#151b24"/>',
             '<style>text{font-family:monospace;fill:#e8edf2;font-size:10px}'
             '.wire{fill:none;stroke:#72c8b5;stroke-width:.65;stroke-linejoin:round}</style>']
    for item_index, item in enumerate(results):
        raw = (Path(source) / item["file"]).read_bytes()
        nv, nt = struct.unpack_from("<II", raw, 8)
        verts = [struct.unpack_from("<8f", raw, 16 + i * 32)[:3] for i in range(nv)]
        tris_off = 16 + nv * 32
        projected = [((x-z)*0.70710678, (x+z)*0.40824829-y*0.81649658)
                     for x, y, z in verts]
        min_x, max_x = min(p[0] for p in projected), max(p[0] for p in projected)
        min_y, max_y = min(p[1] for p in projected), max(p[1] for p in projected)
        span = max(max_x-min_x, max_y-min_y, 1e-8)
        scale = 118.0 / span
        ox = (cell_w - (max_x-min_x)*scale) * 0.5 - min_x*scale
        oy = 132 - (cell_h - 30 - (max_y-min_y)*scale) * 0.5 + min_y*scale
        points = [(ox+x*scale, oy-y*scale) for x, y in projected]
        step = max(1, math.ceil(nt / 500))
        paths = []
        for tri_index in range(0, nt, step):
            a, b, d = struct.unpack_from("<3H", raw, tris_off + tri_index * 6)
            pa, pb, pd = points[a], points[b], points[d]
            paths.append(f'M{pa[0]:.2f},{pa[1]:.2f} L{pb[0]:.2f},{pb[1]:.2f} '
                         f'L{pd[0]:.2f},{pd[1]:.2f} Z')
        x0, y0 = (item_index % columns)*cell_w, (item_index // columns)*cell_h
        parts.append(f'<g transform="translate({x0},{y0})">')
        parts.append(f'<rect x="3" y="3" width="184" height="164" rx="5" '
                     f'fill="#202a36" stroke="#39495b"/>')
        parts.append(f'<path class="wire" d="{" ".join(paths)}"/>')
        parts.append(f'<text x="8" y="15">{item["file"]}</text>')
        parts.append(f'<text x="8" y="160">{nv} verts / {nt} tris</text>')
        parts.append('</g>')
    parts.append('</svg>')
    Path(destination).write_text("\\n".join(parts) + "\\n", encoding="utf-8")


def analyze_directory(source: Path, output: Path) -> dict:
    files = sorted(Path(source).glob("*.ppmg"), key=lambda p: p.name.lower())
    results, errors = [], []
    for path in files:
        try:
            results.append(analyze_ppmg(path))
        except (OSError, ValueError, struct.error) as exc:
            errors.append({"file": path.name, "error": str(exc)})
    report = {
        "schema": "ben10-ppmg-geometry-diagnostics-v1",
        "candidate_count": len(files), "analyzed_count": len(results),
        "error_count": len(errors), "role_assignments": 0,
        "policy": "No candidate is identified as player/environment without visual verification",
        "candidates": results, "errors": errors,
    }
    output = Path(output)
    output.mkdir(parents=True, exist_ok=True)
    contact_sheet = output / "ppmg_wireframe_contact_sheet.svg"
    write_wireframe_contact_sheet(source, results, contact_sheet)
    report["wireframe_contact_sheet"] = contact_sheet.name
    (output / "ppmg_geometry_report.json").write_text(
        json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    fields = ["file", "vertices", "triangles", "extents", "uv_min", "uv_max",
              "zero_normals", "unreferenced_vertices", "triangles_repeated_indices",
              "triangles_zero_area", "candidate_role"]
    with (output / "ppmg_geometry_report.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        for row in results:
            writer.writerow({key: json.dumps(row[key]) if isinstance(row[key], (list, dict)) else row[key]
                             for key in fields})
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, required=True, help="Directory containing PPMG files")
    parser.add_argument("--output", type=Path, required=True, help="Directory for JSON/CSV reports")
    args = parser.parse_args()
    report = analyze_directory(args.input, args.output)
    print(json.dumps({key: report[key] for key in
                      ("candidate_count", "analyzed_count", "error_count", "role_assignments")},
                     indent=2))
    return 0 if report["error_count"] == 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
