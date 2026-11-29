#!/usr/bin/env python3
from __future__ import annotations
"""Convert a static Wavefront OBJ mesh into the bounded PPMG v1 runtime format.

PPMG is an intermediate mesh contract compatible with the public
PocketPort Anything PPMG v1 reader layout. This converter is independent
and intentionally supports only static triangle geometry.
"""
from __future__ import annotations

import argparse
import math
import pathlib
import struct
from collections.abc import Iterable

MAX_VERTICES = 4096
MAX_TRIANGLES = 4096
HEADER = struct.Struct("<4sHHII")
VERTEX = struct.Struct("<8f")
TRIANGLE = struct.Struct("<3H")


class ObjError(ValueError):
    pass


def _index(token: str, count: int, kind: str) -> int:
    try:
        value = int(token)
    except ValueError as exc:
        raise ObjError(f"Invalid OBJ {kind} index: {token}") from exc
    if value == 0:
        raise ObjError(f"OBJ {kind} index cannot be zero")
    resolved = value - 1 if value > 0 else count + value
    if not 0 <= resolved < count:
        raise ObjError(f"OBJ {kind} index outside declared array")
    return resolved


def convert_obj(source: pathlib.Path, destination: pathlib.Path, *,
                scale: float = 1.0, center: bool = True) -> dict:
    if not math.isfinite(scale) or scale <= 0 or scale > 10000:
        raise ObjError("Scale must be finite and in (0, 10000]")
    if source.is_symlink() or not source.is_file():
        raise ObjError("OBJ input must be a regular, non-symlink file")
    if source.stat().st_size > 16 * 1024 * 1024:
        raise ObjError("OBJ exceeds 16 MiB input budget")
    if destination.exists():
        raise ObjError("Refusing to overwrite existing output")

    positions: list[tuple[float, float, float]] = []
    uvs: list[tuple[float, float]] = []
    normals: list[tuple[float, float, float]] = []
    vertices: list[tuple[float, ...]] = []
    triangles: list[tuple[int, int, int]] = []
    cache: dict[tuple[object, ...], int] = {}

    def add_vertex(key: tuple[int, int | None, int | None],
                   face_normal: tuple[float, float, float]) -> int:
        cache_key = (*key, face_normal if key[2] is None else None)
        if cache_key in cache:
            return cache[cache_key]
        pi, ti, ni = key
        pos = positions[pi]
        uv = uvs[ti] if ti is not None else (0.0, 0.0)
        normal = normals[ni] if ni is not None else face_normal
        if len(vertices) >= MAX_VERTICES:
            raise ObjError(f"Mesh exceeds {MAX_VERTICES} vertices")
        idx = len(vertices)
        vertices.append((*pos, *normal, *uv))
        cache[cache_key] = idx
        return idx

    for line_no, line in enumerate(source.read_text(encoding="utf-8", errors="strict").splitlines(), 1):
        parts = line.strip().split()
        if not parts or parts[0].startswith("#"):
            continue
        tag, values = parts[0], parts[1:]
        try:
            if tag == "v":
                if len(values) < 3:
                    raise ObjError(f"Line {line_no}: short vertex")
                row = tuple(float(v) for v in values[:3])
                if not all(math.isfinite(v) for v in row):
                    raise ObjError(f"Line {line_no}: non-finite position")
                positions.append(row)
            elif tag == "vt":
                if len(values) < 2:
                    raise ObjError(f"Line {line_no}: short UV")
                row = tuple(float(v) for v in values[:2])
                if not all(math.isfinite(v) for v in row):
                    raise ObjError(f"Line {line_no}: non-finite UV")
                uvs.append(row)
            elif tag == "vn":
                if len(values) < 3:
                    raise ObjError(f"Line {line_no}: short normal")
                row = tuple(float(v) for v in values[:3])
                if not all(math.isfinite(v) for v in row):
                    raise ObjError(f"Line {line_no}: non-finite normal")
                normals.append(row)
            elif tag == "f":
                if len(values) < 3:
                    raise ObjError(f"Line {line_no}: face needs at least 3 vertices")
                keys = []
                for item in values:
                    fields = item.split("/")
                    pi = _index(fields[0], len(positions), "position")
                    ti = _index(fields[1], len(uvs), "UV") if len(fields) > 1 and fields[1] else None
                    ni = _index(fields[2], len(normals), "normal") if len(fields) > 2 and fields[2] else None
                    keys.append((pi, ti, ni))
                for i in range(1, len(keys) - 1):
                    tri_keys = (keys[0], keys[i], keys[i + 1])
                    a, b, c = (positions[k[0]] for k in tri_keys)
                    ab = (b[0]-a[0], b[1]-a[1], b[2]-a[2])
                    ac = (c[0]-a[0], c[1]-a[1], c[2]-a[2])
                    n = (ab[1]*ac[2]-ab[2]*ac[1],
                         ab[2]*ac[0]-ab[0]*ac[2],
                         ab[0]*ac[1]-ab[1]*ac[0])
                    length = math.sqrt(sum(v*v for v in n))
                    if length <= 1e-12:
                        raise ObjError(f"Line {line_no}: degenerate triangle")
                    face_normal = tuple(v/length for v in n)
                    tri = tuple(add_vertex(k, face_normal) for k in tri_keys)
                    triangles.append(tri)
                    if len(triangles) > MAX_TRIANGLES:
                        raise ObjError(f"Mesh exceeds {MAX_TRIANGLES} triangles")
        except (ValueError, OverflowError) as exc:
            if isinstance(exc, ObjError):
                raise
            raise ObjError(f"Line {line_no}: {exc}") from exc

    if not vertices or not triangles:
        raise ObjError("OBJ contains no triangle mesh")
    if center:
        mins = [min(v[i] for v in vertices) for i in range(3)]
        maxs = [max(v[i] for v in vertices) for i in range(3)]
        origin = [(mins[i] + maxs[i]) * 0.5 for i in range(3)]
    else:
        origin = [0.0, 0.0, 0.0]

    destination.parent.mkdir(parents=True, exist_ok=True)
    with destination.open("xb") as out:
        out.write(HEADER.pack(b"PPMG", 1, 0, len(vertices), len(triangles)))
        for row in vertices:
            x, y, z, nx, ny, nz, u, v = row
            out.write(VERTEX.pack((x-origin[0])*scale, (y-origin[1])*scale,
                                  (z-origin[2])*scale, nx, ny, nz, u, v))
        for tri in triangles:
            out.write(TRIANGLE.pack(*tri))
    return {"format": "PPMG", "version": 1, "vertices": len(vertices),
            "triangles": len(triangles), "centered": center, "scale": scale,
            "output": str(destination), "bytes": destination.stat().st_size}


def main(argv: Iterable[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path)
    parser.add_argument("--scale", type=float, default=1.0)
    parser.add_argument("--keep-origin", action="store_true")
    args = parser.parse_args(argv)
    import json
    print(json.dumps(convert_obj(args.input, args.output, scale=args.scale,
                                 center=not args.keep_origin), indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
