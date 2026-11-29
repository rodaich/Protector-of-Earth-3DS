#!/usr/bin/env python3
"""Resolve PSP NIDs against a pinned, provenance-tracked XML catalog."""
from __future__ import annotations

import argparse
import json
import re
import sys
import xml.etree.ElementTree as ET
from collections import Counter
from pathlib import Path


def parse_catalog(path: Path) -> dict[int, list[str]]:
    root = ET.parse(path).getroot()
    catalog: dict[int, list[str]] = {}
    for entry in root.findall(".//FUNCTION"):
        nid_text = (entry.findtext("NID") or "").strip()
        name = (entry.findtext("NAME") or "").strip()
        if not nid_text or not name:
            continue
        try:
            nid = int(nid_text, 0)
        except ValueError:
            continue
        catalog.setdefault(nid, [])
        if name not in catalog[nid]:
            catalog[nid].append(name)
    return catalog


def annotate_nid(item: dict, catalog: dict[int, list[str]]) -> dict:
    result = dict(item)
    try:
        nid = int(str(item.get("nid", "")), 0)
    except ValueError:
        nid = -1
    names = catalog.get(nid, [])
    result["name_candidates"] = names
    result["resolution"] = "unresolved" if not names else ("matched" if len(names) == 1 else "ambiguous")
    return result


def enrich_report(report: dict, catalog: dict[int, list[str]], source: str) -> dict:
    output = dict(report)
    summary = Counter()
    for file_report in output.get("files", []):
        elf = file_report.get("elf")
        if not isinstance(elf, dict):
            continue
        imports = []
        for library in elf.get("psp_imports", []):
            enriched_library = dict(library)
            enriched_library["nids"] = [
                annotate_nid(nid, catalog) for nid in library.get("nids", [])
            ]
            for nid in enriched_library["nids"]:
                summary[nid["resolution"]] += 1
            imports.append(enriched_library)
        elf["psp_imports"] = imports
        exports = []
        for library in elf.get("psp_exports", []):
            enriched_library = dict(library)
            enriched_library["entries"] = [
                annotate_nid(entry, catalog) for entry in library.get("entries", [])
            ]
            for entry in enriched_library["entries"]:
                summary["export_" + entry["resolution"]] += 1
            exports.append(enriched_library)
        elf["psp_exports"] = exports
        elf["nid_resolution_summary"] = dict(sorted(summary.items()))
    output["nid_catalog"] = {
        "source": source,
        "entry_count": sum(len(names) for names in catalog.values()),
        "unique_nid_count": len(catalog),
        "collision_count": sum(1 for names in catalog.values() if len(names) > 1),
        "note": "NID names are catalog candidates, not proof of a library-specific match. Ambiguous IDs remain unresolved by design."
    }
    output["nid_resolution_summary"] = dict(sorted(summary.items()))
    return output


def main() -> int:
    parser = argparse.ArgumentParser(description="Resolve PSP NIDs using a documented XML catalog.")
    parser.add_argument("report", type=Path)
    parser.add_argument("--catalog", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--source", required=True)
    args = parser.parse_args()
    try:
        report = json.loads(args.report.read_text(encoding="utf-8"))
        catalog = parse_catalog(args.catalog)
        enriched = enrich_report(report, catalog, args.source)
        args.output.write_text(json.dumps(enriched, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        print(json.dumps({"catalog": enriched["nid_catalog"],
            "resolution_summary": enriched["nid_resolution_summary"]}, ensure_ascii=False))
    except (OSError, ET.ParseError, json.JSONDecodeError) as exc:
        print(f"erro: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
