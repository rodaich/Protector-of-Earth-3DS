#!/usr/bin/env python3
"""Fingerprint proprietary PSP R4S/R4M assets without assuming their format."""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
import math
import pathlib
import statistics
import struct
from typing import Iterable

SIGNATURES = {
    b"DDS ": "DDS",
    b"\x89PNG\r\n\x1a\n": "PNG",
    b"\xff\xd8\xff": "JPEG",
    b"RIFF": "RIFF",
    b"OggS": "OGG",
    b"PSMF": "PSMF/PMF",
    b"\x1f\x8b": "GZIP",
    b"\x78\x9c": "ZLIB_78_9C",
    b"\x78\xda": "ZLIB_78_DA",
    b"\x78\x01": "ZLIB_78_01",
    b"TIM2": "TIM2",
    b"\x00\x00\x01\xba": "MPEG_PS_PACK",
}


def entropy(data: bytes) -> float:
    if not data:
        return 0.0
    counts = collections.Counter(data)
    n = len(data)
    return -sum((count / n) * math.log2(count / n) for count in counts.values())


def signatures(data: bytes) -> list[dict[str, object]]:
    hits = []
    for sig, name in SIGNATURES.items():
        start = 0
        while True:
            pos = data.find(sig, start)
            if pos < 0:
                break
            hits.append({"name": name, "offset": pos})
            start = pos + 1
            if len(hits) >= 64:
                return hits
    return sorted(hits, key=lambda item: int(item["offset"]))


def analyze_file(path: pathlib.Path, root: pathlib.Path) -> dict[str, object]:
    digest = hashlib.sha256()
    prefix = b""
    total = 0
    histogram: collections.Counter[int] = collections.Counter()
    with path.open("rb") as stream:
        while True:
            block = stream.read(1024 * 1024)
            if not block:
                break
            if len(prefix) < 1024 * 1024:
                prefix += block[: 1024 * 1024 - len(prefix)]
            digest.update(block)
            total += len(block)
            histogram.update(block)
    h = 0.0
    if total:
        h = -sum((count / total) * math.log2(count / total) for count in histogram.values() if count)
    return {
        "path": path.relative_to(root).as_posix(),
        "extension": path.suffix.lower(),
        "size": total,
        "sha256": digest.hexdigest(),
        "prefix_hex": prefix[:32].hex(),
        "entropy": round(h, 4),
        "signatures": signatures(prefix),
        "u32le": list(struct.unpack("<8I", prefix[:32])) if len(prefix) >= 32 else [],
    }


def scan(root: pathlib.Path) -> dict[str, object]:
    files = sorted(p for p in root.rglob("*") if p.is_file() and p.suffix.lower() in {".r4s", ".r4m"})
    records = [analyze_file(path, root) for path in files]
    by_ext: dict[str, list[dict[str, object]]] = collections.defaultdict(list)
    for record in records:
        by_ext[str(record["extension"])].append(record)
    summary = {}
    for ext, items in sorted(by_ext.items()):
        sizes = [int(item["size"]) for item in items]
        summary[ext] = {
            "count": len(items),
            "total_bytes": sum(sizes),
            "min_size": min(sizes),
            "median_size": statistics.median(sizes),
            "max_size": max(sizes),
            "unique_prefixes": len({item["prefix_hex"] for item in items}),
            "signature_hits": sum(len(item["signatures"]) for item in items),
            "entropy_mean": round(statistics.mean(float(item["entropy"]) for item in items), 4),
        }
    report: dict[str, object] = {
        "format": "r4-asset-fingerprint-v1",
        "root": str(root),
        "file_count": len(records),
        "summary_by_extension": summary,
        "files": records,
        "notes": [
            "Fingerprints are observations, not a decoded format specification.",
            "High entropy can indicate compression or encryption; it does not distinguish them.",
            "Embedded signatures are reported only in the first MiB of each file.",
        ],
    }
    # Some repository snapshots contain the scanner's inventory but omit the
    # copyrighted game payload itself. Preserve that evidence without pretending
    # that metadata is equivalent to raw binary fingerprints.
    inventory_path = root / "asset_summary.json"
    if not records and inventory_path.is_file():
        inventory = json.loads(inventory_path.read_text(encoding="utf-8"))
        counts = inventory.get("extension_counts", {})
        r4_counts = {ext: count for ext, count in counts.items() if ext.lower() in {".r4s", ".r4m"}}
        manifest_path = root / "game_manifest.json"
        manifest_files = []
        if manifest_path.is_file():
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
            manifest_files = [
                item for item in manifest.get("files", [])
                if str(item.get("extension", pathlib.Path(str(item.get("relative_path", ""))).suffix)).lower() in {".r4s", ".r4m"}
            ]
        by_extension = {}
        for ext in (".r4s", ".r4m"):
            entries = [item for item in manifest_files if str(item.get("extension", pathlib.Path(str(item.get("relative_path", ""))).suffix)).lower() == ext]
            by_extension[ext] = {
                "count": len(entries),
                "total_bytes": sum(int(item.get("size_bytes", 0)) for item in entries),
                "largest": sorted(entries, key=lambda item: int(item.get("size_bytes", 0)), reverse=True)[:20],
            }
        report["metadata_inventory"] = {
            "source": "asset_summary.json + game_manifest.json",
            "raw_files_present": 0,
            "expected_r4_counts": r4_counts,
            "metadata_file_counts": {ext: value["count"] for ext, value in by_extension.items()},
            "metadata_total_bytes": {ext: value["total_bytes"] for ext, value in by_extension.items()},
            "largest_files_by_extension": {ext: value["largest"] for ext, value in by_extension.items()},
            "metadata_only": True,
            "asset_candidates": [
                item for item in inventory.get("asset_candidates", [])
                if str(item.get("extension", "")).lower() in {".r4s", ".r4m"}
            ],
        }
        report["notes"].append(
            "Raw R4S/R4M payloads were not present in this checkout; names, sizes and hashes come from game_manifest.json only."
        )
    return report


def main(argv: Iterable[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=pathlib.Path)
    parser.add_argument("-o", "--output", type=pathlib.Path, default=pathlib.Path("r4_asset_report.json"))
    args = parser.parse_args(argv)
    report = scan(args.root)
    args.output.write_text(json.dumps(report, indent=2), encoding="utf-8")
    print(json.dumps({"file_count": report["file_count"], "summary": report["summary_by_extension"], "output": str(args.output)}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
