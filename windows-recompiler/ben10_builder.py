#!/usr/bin/env python3
"""Ben 10 PSP -> New 3DS build preparation.

This stage validates the user's ULUS10307 ISO, extracts the game locally,
inspects the unencrypted BOOT.BIN PRX, and optionally runs PSPRecomp AOT
code generation. It deliberately does not label the result as a playable
3DSX/CIA: the Ben 10-specific runtime/HLE/rendering profile is still required.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import struct
import subprocess
import sys
import zipfile
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from pipeline import run_pipeline
from tools.psp_prx_inspect import inspect_file
from tools.psp_prx_loader import build_load_image, PrxLoadError

EXPECTED_DISC_ID = "ULUS10307"
DEFAULT_LOAD_BASE = "0x08804000"  # PSPRecomp default; provisional for this title.
DEFAULT_UNIT_SPAN = 16384


class BuilderError(RuntimeError):
    pass


def parse_param_sfo(data: bytes) -> dict[str, str]:
    """Read bounded string values from a PARAM.SFO file."""
    if len(data) < 20 or data[:4] != b"\x00PSF":
        raise BuilderError("PARAM.SFO has an invalid header.")
    key_table, value_table, count = struct.unpack_from("<III", data, 8)
    if count > 4096 or 20 + count * 16 > len(data):
        raise BuilderError("PARAM.SFO index table is outside the file.")
    result: dict[str, str] = {}
    for index in range(count):
        entry = 20 + index * 16
        key_offset, fmt, value_len, value_max, data_offset = struct.unpack_from("<HHIII", data, entry)
        key_at = key_table + key_offset
        if key_at >= len(data):
            raise BuilderError(f"PARAM.SFO key {index} is outside the file.")
        key_end = data.find(b"\0", key_at)
        if key_end < 0 or key_end >= value_table:
            raise BuilderError(f"PARAM.SFO key {index} is not terminated.")
        key = data[key_at:key_end].decode("ascii", "replace")
        value_at = value_table + data_offset
        if value_len > value_max or value_at > len(data) or value_len > len(data) - value_at:
            raise BuilderError(f"PARAM.SFO value {key!r} is outside the file.")
        if fmt in (0x0204, 0x0004):
            raw = data[value_at:value_at + value_len].split(b"\0", 1)[0]
            result[key] = raw.decode("utf-8", "replace").strip()
    return result


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def safe_extract_sdk(archive: Path, destination: Path) -> Path:
    """Extract only the generic PSPRecomp executable/headers/runtime libraries.

    The P3P3DS patch list is intentionally excluded: it contains Persona 3
    addresses and must never be applied to Ben 10.
    """
    destination.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(archive) as bundle:
        selected = []
        for member in bundle.infolist():
            normalized = member.filename.replace(chr(92), "/")
            if "/sdk/" not in normalized:
                continue
            relative = normalized.split("/sdk/", 1)[1]
            if ".." in Path(relative).parts or relative.startswith("/"):
                raise BuilderError(f"Unsafe SDK archive path: {member.filename}")
            if (relative in ("bin/psp_recomp.exe", "bin/psp_recomp", "VERSION")
                    or relative.startswith("include/psprecomp/")
                    or relative.startswith("lib/")):
                selected.append((member, relative))
        if not any(relative in ("bin/psp_recomp.exe", "bin/psp_recomp")
                   for _, relative in selected):
            raise BuilderError("The selected ZIP does not contain sdk/bin/psp_recomp(.exe).")
        for member, relative in selected:
            if member.is_dir():
                continue
            target = destination / relative
            target.parent.mkdir(parents=True, exist_ok=True)
            with bundle.open(member) as src, target.open("wb") as dst:
                shutil.copyfileobj(src, dst)
    return destination


def _tool_path(sdk: Path) -> Path:
    candidates = [sdk / "bin" / "psp_recomp.exe", sdk / "bin" / "psp_recomp"]
    for candidate in candidates:
        if candidate.is_file():
            return candidate
    raise BuilderError("PSPRecomp was not found in the imported SDK.")


def find_bundled_recompiler() -> Path | None:
    """Find the PSPRecomp executable shipped beside the standalone Builder."""
    executable_dir = Path(sys.executable).resolve().parent
    candidates = (
        ROOT / "tools" / "psp_recomp.exe",
        ROOT / "tools" / "psp_recomp",
        ROOT / "bin" / "psp_recomp.exe",
        executable_dir / "tools" / "psp_recomp.exe",
        executable_dir / "tools" / "psp_recomp",
        executable_dir / "psp_recomp.exe",
    )
    return next((path for path in candidates if path.is_file()), None)


def run_aot_codegen(boot_elf: Path, tool: Path, output: Path,
                    load_base: str = DEFAULT_LOAD_BASE) -> dict[str, Any]:
    tool = tool.expanduser().resolve()
    if not tool.is_file():
        raise BuilderError(f"PSPRecomp executable not found: {tool}")
    generated = output / "aot-generated"
    generated.mkdir(parents=True, exist_ok=True)
    command = [str(tool), str(boot_elf), "--auto", str(generated),
               load_base, str(DEFAULT_UNIT_SPAN)]
    log_path = output / "psp-recomp.log"
    with log_path.open("w", encoding="utf-8", errors="replace") as log:
        completed = subprocess.run(command, cwd=output, stdout=log,
                                   stderr=subprocess.STDOUT, check=False)
    if completed.returncode:
        tail = log_path.read_text(encoding="utf-8", errors="replace")[-6000:]
        raise BuilderError(f"PSPRecomp AOT generation failed (exit {completed.returncode}).\n{tail}")
    report_path = generated / "auto_codegen_report.json"
    if not report_path.is_file():
        raise BuilderError("PSPRecomp exited successfully but did not write auto_codegen_report.json.")
    report = json.loads(report_path.read_text(encoding="utf-8"))
    report["load_base"] = load_base
    report["load_base_status"] = "provisional-default-not-verified-on-Ben10"
    report["command"] = command
    return report


def run_builder(iso: Path, output: Path, sdk_zip: Path | None = None,
                load_base: str = DEFAULT_LOAD_BASE, generate_aot: bool = True) -> dict[str, Any]:
    iso = iso.expanduser().resolve()
    output = output.expanduser().resolve()
    if not iso.is_file():
        raise BuilderError(f"ISO not found: {iso}")
    output.mkdir(parents=True, exist_ok=True)

    analysis = run_pipeline(iso, output / "analysis")
    extracted = output / "analysis" / "workspace" / "umd"
    sfo_path = extracted / "PSP_GAME" / "PARAM.SFO"
    if not sfo_path.is_file():
        raise BuilderError("PSP_GAME/PARAM.SFO is missing from the selected ISO.")
    identity = parse_param_sfo(sfo_path.read_bytes())
    disc_id = identity.get("DISC_ID", "").replace("-", "").upper()
    if disc_id != EXPECTED_DISC_ID:
        raise BuilderError(f"Wrong game image: DISC_ID={identity.get('DISC_ID', 'missing')!r}; expected ULUS-10307.")
    boot_path = extracted / "PSP_GAME" / "SYSDIR" / "BOOT.BIN"
    if not boot_path.is_file():
        raise BuilderError("BOOT.BIN is missing. This build path requires the ELF/PRX image from the disc.")
    boot_report = inspect_file(boot_path)
    elf = boot_report.get("elf", {})
    if boot_report.get("container") != "ELF" or elf.get("machine_id") != 8 or elf.get("type") != "0xffa0":
        raise BuilderError("BOOT.BIN is not the expected ELF32 little-endian MIPS PSP PRX.")
    if not elf.get("relocation_total"):
        raise BuilderError("BOOT.BIN contains no inventoried PSP relocation entries; refusing AOT generation.")

    relocation_image = None
    relocation_error = None
    try:
        relocation_image = build_load_image(
            boot_path, output / "relocated-boot", int(load_base, 0)
        )
    except (PrxLoadError, OSError, ValueError, struct.error) as exc:
        relocation_error = str(exc)

    blockers = [
        "The PSPRecomp load base is provisional until the Ben 10 PRX load address is verified against the runtime.",
        "The relocated PT_LOAD images are diagnostic only; imports/HLE, runtime bootstrap and ARM11 translation are still missing.",
        "A CIA requires a validated Ben 10 3DS executable plus 3DS metadata/banner/icon; packaging a placeholder would not make the PSP game playable.",
    ]
    if relocation_error:
        blockers.insert(0, "PSP PRX relocation image was not produced: " + relocation_error)

    report: dict[str, Any] = {
        "schema": "ben10-builder-preflight-v2",
        "game": {"title": identity.get("TITLE", "Ben 10: Protector of Earth"),
                 "disc_id": disc_id, "version": identity.get("DISC_VERSION", "")},
        "source_iso": {"path": str(iso), "size_bytes": iso.stat().st_size, "sha256": sha256(iso)},
        "analysis": {"status": analysis["pipeline_status"],
                     "extracted_files": analysis["extracted_file_count"],
                     "r4_archives": len(analysis["r4_archives"])},
        "boot_elf": boot_report,
        "relocation_image": relocation_image,
        "relocation_error": relocation_error,
        "aot_codegen": None,
        "outputs": {"3dsx": "BLOCKED", "cia": "BLOCKED", "cmg": "UNSPECIFIED"},
        "build_status": "RELOCATION_IMAGE_READY_RUNTIME_PENDING" if relocation_image else "PREFLIGHT_ONLY",
        "blockers": blockers,
    }
    recompiler = None
    if sdk_zip:
        sdk = safe_extract_sdk(sdk_zip.expanduser().resolve(), output / "sdk")
        recompiler = _tool_path(sdk)
        report["sdk"] = {
            "version": (sdk / "VERSION").read_text(encoding="utf-8").strip()
                       if (sdk / "VERSION").is_file() else "unknown",
            "psp_recomp": str(recompiler),
            "p3p_specific_patches_excluded": True,
        }
    else:
        recompiler = find_bundled_recompiler()
        if recompiler:
            report["sdk"] = {"source": "bundled-with-builder", "psp_recomp": str(recompiler)}

    if generate_aot:
        if not relocation_image:
            report["aot_codegen"] = {
                "status": "BLOCKED_RELOCATION_IMAGE",
                "reason": relocation_error or "PSP relocation image is unavailable",
            }
        elif not recompiler:
            report["aot_codegen"] = {
                "status": "BLOCKED_RECOMPILER_MISSING",
                "reason": "The standalone package must include tools/psp_recomp.exe; no external SDK was selected.",
            }
        else:
            report["aot_codegen"] = run_aot_codegen(boot_path, recompiler, output, load_base)
            report["build_status"] = "AOT_GENERATED_RUNTIME_PROFILE_PENDING"
    report_path = output / "ben10-builder-report.json"
    report_path.write_text(json.dumps(report, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--iso", required=True, type=Path)
    parser.add_argument("--sdk-zip", type=Path, help="P3P3DS-Builder SDK ZIP (0.3.3 or compatible)")
    parser.add_argument("--output", type=Path, default=Path("Ben10_Builder_Output"))
    parser.add_argument("--load-base", default=DEFAULT_LOAD_BASE)
    parser.add_argument("--skip-aot", action="store_true")
    args = parser.parse_args()
    try:
        report = run_builder(args.iso, args.output, args.sdk_zip, args.load_base, not args.skip_aot)
    except (BuilderError, OSError, ValueError, zipfile.BadZipFile) as exc:
        print(f"Builder failed: {exc}", file=sys.stderr)
        return 2
    print(json.dumps({"build_status": report["build_status"],
                      "disc_id": report["game"]["disc_id"],
                      "aot_codegen": report["aot_codegen"],
                      "outputs": report["outputs"],
                      "report": str(args.output.resolve() / "ben10-builder-report.json")},
                     indent=2, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
