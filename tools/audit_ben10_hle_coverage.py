#!/usr/bin/env python3
"""Audit Ben 10 PSP imports against reusable P3P3DS HLE registrations.

This is a static coverage inventory only. A matching NID does not prove that
the upstream implementation has correct Ben 10 semantics or ABI behaviour.
The P3P3DS aggregator and its P3P-specific module manager are reported separately.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from tools.psp_prx_inspect import inspect_file
from tools.resolve_psp_nids import parse_catalog

DIRECT = re.compile(
    r'register_hle\s*\(\s*"([^"]+)"\s*,\s*(0x[0-9a-fA-F]+)u?'
)
REG_LIBRARY = re.compile(
    r'register_hle\s*\(\s*"([^"]+)"\s*,\s*nid\b'
)
REG_CALL = re.compile(r'\breg\s*\(\s*(0x[0-9a-fA-F]+)u?\s*[,)]')
REG_LIST = re.compile(r'for\s*\([^)]*\{([^}]*)\}[^)]*\)\s*\{\s*reg\s*\(\s*nid\b', re.S)
DIRECT_REG_LIST = re.compile(r'for\s*\([^)]*\{([^}]*)\}[^)]*\)\s*\{\s*runtime\.register_hle\s*\(\s*"([^"]+)"\s*,\s*nid\b', re.S)
NID_ARRAY = re.compile(r'(?:const\s+)?struct\s*\{[^}]*\bnid\b[^}]*\}\s*(\w+)\[\]\s*=\s*\{(.*?)\};', re.S)
NID_ARRAY_REGISTER = re.compile(r'for\s*\(\s*(?:const\s+)?(?:auto|[\w:<>]+)\s*&?\s*(\w+)\s*:\s*(\w+)\s*\)\s*\{.*?register_hle\s*\(\s*"([^"]+)"\s*,\s*\1\.nid\b', re.S)
HEX_NID = re.compile(r'0x[0-9a-fA-F]+')


def _read_hle_bindings(p3p3ds_root: Path, ben10_runtime_root: Path | None = None):
    hle_dir = p3p3ds_root / "core" / "src" / "hle"
    if not hle_dir.is_dir():
        raise FileNotFoundError(f"P3P3DS HLE source directory not found: {hle_dir}")
    reusable = set()
    profile_specific = set()
    by_source = Counter()

    for path in sorted(hle_dir.glob("*.cpp")):
        source = path.read_text(encoding="utf-8", errors="replace")
        target = profile_specific if path.name in {"hle_modules.cpp", "modulemgr.cpp"} else reusable

        for match in DIRECT.finditer(source):
            target.add((match.group(1), int(match.group(2), 16)))
            by_source[path.name] += 1

        library_matches = list(REG_LIBRARY.finditer(source))
        if library_matches:
            library = library_matches[0].group(1)
            for match in REG_CALL.finditer(source):
                target.add((library, int(match.group(1), 16)))
                by_source[path.name] += 1
            for match in REG_LIST.finditer(source):
                for token in HEX_NID.findall(match.group(1)):
                    target.add((library, int(token, 16)))
                    by_source[path.name] += 1

        for match in DIRECT_REG_LIST.finditer(source):
            library = match.group(2)
            for token in HEX_NID.findall(match.group(1)):
                target.add((library, int(token, 16)))
                by_source[path.name] += 1

        array_libraries = {array_name: library for _item_name, array_name, library in NID_ARRAY_REGISTER.findall(source)}
        for match in NID_ARRAY.finditer(source):
            array_name, body = match.groups()
            library = array_libraries.get(array_name)
            if library:
                for nid_match in re.finditer(r'\{\s*(0x[0-9a-fA-F]+)u?\s*,', body):
                    target.add((library, int(nid_match.group(1), 16)))
                    by_source[path.name] += 1

    ben10_native = set()
    runtime_dir = ben10_runtime_root or (ROOT / "runtime" / "ben10")
    if runtime_dir.is_dir():
        for path in sorted(runtime_dir.glob("*.cpp")):
            source = path.read_text(encoding="utf-8", errors="replace")
            for match in DIRECT.finditer(source):
                ben10_native.add((match.group(1), int(match.group(2), 16)))
                by_source["ben10:" + path.name] += 1
            for match in DIRECT_REG_LIST.finditer(source):
                for token in HEX_NID.findall(match.group(1)):
                    ben10_native.add((match.group(2), int(token, 16)))
                    by_source["ben10:" + path.name] += 1
            array_libraries = {array_name: library for _item_name, array_name, library in NID_ARRAY_REGISTER.findall(source)}
            for match in NID_ARRAY.finditer(source):
                array_name, body = match.groups()
                library = array_libraries.get(array_name)
                if library:
                    for nid_match in re.finditer(r'\{\s*(0x[0-9a-fA-F]+)u?\s*,', body):
                        ben10_native.add((library, int(nid_match.group(1), 16)))
                        by_source["ben10:" + path.name] += 1

    return reusable, profile_specific, ben10_native, dict(sorted(by_source.items()))


def _read_ben10_imports(boot_path: Path):
    report = inspect_file(boot_path)
    if report.get("container") != "ELF":
        raise ValueError("BOOT.BIN must be a decrypted ELF32 PSP PRX for HLE import audit")
    elf = report.get("elf", {})
    if elf.get("machine_id") != 8 or elf.get("type") != "0xffa0":
        raise ValueError("BOOT.BIN is not an EM_MIPS ET_SCE_PRX image")
    imports = []
    for library in elf.get("psp_imports", []):
        name = library.get("library_name")
        if not name:
            continue
        for item in library.get("nids", []):
            try:
                nid = int(str(item.get("nid", "")), 0)
            except ValueError:
                continue
            imports.append((name, nid, item.get("kind", "function")))
    return report, imports


def audit(boot_path: Path, p3p3ds_root: Path, nid_catalog_path: Path | None = None, ben10_runtime_root: Path | None = None) -> dict:
    source_report, imports = _read_ben10_imports(boot_path)
    catalog = parse_catalog(nid_catalog_path) if nid_catalog_path else {}
    catalog_info = None
    if nid_catalog_path:
        catalog_bytes = nid_catalog_path.read_bytes()
        catalog_info = {
            "source": "pspdev/psp-ghidra-scripts/ppsspp_niddb_combined_and_verified.xml",
            "source_blob_sha": "bcd734e8a44d6fe84a906236c95fb41a529bca13",
            "sha256": hashlib.sha256(catalog_bytes).hexdigest(),
            "unique_nid_count": len(catalog),
            "note": "Global NID names are candidates, not library-specific proof; collisions remain ambiguous.",
        }
    reusable, profile_specific, ben10_native, by_source = _read_hle_bindings(p3p3ds_root, ben10_runtime_root)
    all_upstream = reusable | profile_specific | ben10_native

    rows = []
    summary = Counter()
    for library, nid, kind in imports:
        key = (library, nid)
        if key in ben10_native:
            status = "BEN10_NATIVE_HLE_IMPLEMENTATION"
        elif key in reusable:
            status = "UPSTREAM_HLE_MATCH_REQUIRES_BEN10_VALIDATION"
        elif key in profile_specific:
            status = "P3P3DS_PROFILE_SPECIFIC_MATCH_DO_NOT_REUSE_BLINDLY"
        elif any(candidate_nid == nid for _candidate_library, candidate_nid in all_upstream):
            status = "NID_EXISTS_IN_DIFFERENT_LIBRARY_ONLY"
        else:
            status = "NO_UPSTREAM_HLE_MATCH"
        summary[status] += 1
        names = catalog.get(nid, [])
        name_resolution = "unresolved" if not names else ("single_candidate" if len(names) == 1 else "ambiguous")
        summary["nid_name_" + name_resolution] += 1
        rows.append({
            "library": library,
            "nid": f"0x{nid:08X}",
            "kind": kind,
            "name_candidates": names,
            "name_resolution": name_resolution,
            "status": status,
        })

    by_library = {}
    for library in sorted({row["library"] for row in rows}):
        library_rows = [row for row in rows if row["library"] == library]
        counts = Counter(row["status"] for row in library_rows)
        by_library[library] = {
            "imports": len(library_rows),
            "upstream_matches": counts["UPSTREAM_HLE_MATCH_REQUIRES_BEN10_VALIDATION"],
            "profile_specific_matches": counts["P3P3DS_PROFILE_SPECIFIC_MATCH_DO_NOT_REUSE_BLINDLY"],
            "different_library_only": counts["NID_EXISTS_IN_DIFFERENT_LIBRARY_ONLY"],
            "unmatched": counts["NO_UPSTREAM_HLE_MATCH"],
        }

    # A concrete, machine-readable backlog. Candidate names are hints from the
    # global NID catalog, never proof of the imported API or its ABI.
    gap_statuses = {
        "NO_UPSTREAM_HLE_MATCH",
        "P3P3DS_PROFILE_SPECIFIC_MATCH_DO_NOT_REUSE_BLINDLY",
    }
    gap_rows = [
        {
            "library": row["library"],
            "nid": row["nid"],
            "kind": row["kind"],
            "name_candidates": row["name_candidates"],
            "status": row["status"],
            "next_action": (
                "implement_or_source_title_compatible_handler"
                if row["status"] == "NO_UPSTREAM_HLE_MATCH"
                else "review_upstream_title_specific_code_before_reuse"
            ),
        }
        for row in rows if row["status"] in gap_statuses
    ]
    gap_rows.sort(key=lambda row: (
        row["status"] != "NO_UPSTREAM_HLE_MATCH",
        row["library"], row["nid"]
    ))
    gap_by_library = {}
    for row in gap_rows:
        entry = gap_by_library.setdefault(row["library"], {
            "unmatched": 0, "profile_specific_review": 0, "items": []
        })
        if row["status"] == "NO_UPSTREAM_HLE_MATCH":
            entry["unmatched"] += 1
        else:
            entry["profile_specific_review"] += 1
        entry["items"].append(row)

    return {
        "schema": "ben10-hle-coverage-audit-v1",
        "game": "Ben 10: Protector of Earth",
        "disc_id": "ULUS10307",
        "boot_sha256": source_report["sha256"],
        "boot_size_bytes": source_report["size_bytes"],
        "import_total": len(imports),
        "unique_library_nid_pairs": len({(lib, nid) for lib, nid, _kind in imports}),
        "summary": dict(sorted(summary.items())),
        "nid_catalog": catalog_info,
        "by_library": by_library,
        "gap_backlog": {
            "unmatched_import_count": sum(1 for row in gap_rows if row["status"] == "NO_UPSTREAM_HLE_MATCH"),
            "profile_specific_review_count": sum(1 for row in gap_rows if row["status"] == "P3P3DS_PROFILE_SPECIFIC_MATCH_DO_NOT_REUSE_BLINDLY"),
            "items": gap_rows,
            "by_library": gap_by_library,
            "note": "NID names are catalog candidates only. Validate library, firmware, call-site ABI and runtime behavior before implementing or reusing a handler.",
        },
        "source_registration_counts": by_source,
        "imports": rows,
        "limitations": [
            "A matching library/NID is only a static registration match, not proof of compatible argument semantics.",
            "P3P3DS profile-specific registrations are separated and must not be copied blindly.",
            "This audit does not execute PSP code or prove that any HLE function is sufficient for Ben 10.",
            "Imports absent from BOOT.BIN may still be required by dynamically loaded PRX modules.",
        ],
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--boot", required=True, type=Path)
    parser.add_argument("--p3p3ds-root", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--nid-catalog", type=Path, help="Optional pinned global PSP NID XML catalog")
    args = parser.parse_args()
    try:
        result = audit(args.boot, args.p3p3ds_root, args.nid_catalog)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(result, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        print(json.dumps({
            "import_total": result["import_total"],
            "summary": result["summary"],
            "output": str(args.output),
        }, indent=2, ensure_ascii=False))
    except (OSError, ValueError, KeyError) as exc:
        print(f"HLE audit failed: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
