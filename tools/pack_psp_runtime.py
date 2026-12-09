#!/usr/bin/env python3
"""Pack a validated relocated PSP PRX report into the bounded B10P v1 runtime format."""
from __future__ import annotations
import argparse
import hashlib
import json
import struct
import sys
from pathlib import Path

MAGIC = b"B10P"
HEADER = struct.Struct("<4sHHIII")
DESCRIPTOR = struct.Struct("<IIIII")


def _u32(value: object, label: str) -> int:
    try:
        result = int(str(value), 0)
    except (TypeError, ValueError) as exc:
        raise ValueError(f"{label} is not a valid integer/address") from exc
    if not 0 <= result <= 0xFFFFFFFF:
        raise ValueError(f"{label} is outside uint32")
    return result


def build_package(report_path: Path, output_path: Path) -> dict:
    report_path = Path(report_path)
    root = report_path.parent
    report = json.loads(report_path.read_text(encoding="utf-8"))
    if report.get("schema") != "ben10-psp-relocated-load-image-v1":
        raise ValueError("unsupported relocated-image report schema")
    if report.get("relocation_unsupported") != 0 or report.get("relocation_invalid") != 0:
        raise ValueError("refusing package: relocation report contains unsupported/invalid entries")
    if report.get("relocation_total", 0) <= 0 or report.get("relocation_applied") != report.get("relocation_total"):
        raise ValueError("refusing package: relocation pass is incomplete")
    module_info = report.get("module_info") or {}
    if module_info.get("gp_status") != "mapped-to-PT_LOAD":
        raise ValueError("refusing package: relocated module GP is not mapped to a PT_LOAD segment")

    metadata = {int(item["program_header_index"]): item for item in report.get("segments", [])}
    outputs = report.get("output_segments", [])
    if not outputs or len(outputs) > 32:
        raise ValueError("report must contain between 1 and 32 output segments")
    entry = _u32(report.get("entry_point_relocated"), "entry point")
    gp = _u32(module_info.get("gp_relocated"), "relocated GP")

    payloads = []
    for item in outputs:
        index = int(item["program_header_index"])
        if index not in metadata:
            raise ValueError(f"segment {index} is missing from PT_LOAD metadata")
        meta = metadata[index]
        path = root / item["file"]
        payload = path.read_bytes()
        expected_size = int(meta["memory_size"])
        if len(payload) != expected_size or int(item["size_bytes"]) != expected_size:
            raise ValueError(f"segment {index} size does not match PT_LOAD memory_size")
        digest = hashlib.sha256(payload).hexdigest()
        if digest.lower() != str(item.get("sha256", "")).lower():
            raise ValueError(f"segment {index} SHA-256 mismatch")
        file_size = int(meta["file_size"])
        if file_size > expected_size:
            raise ValueError(f"segment {index} file_size exceeds memory_size")
        address = _u32(meta["load_address"], f"segment {index} address")
        flags = _u32(meta["flags"], f"segment {index} flags")
        payloads.append((address, file_size, expected_size, flags, payload[:file_size]))

    descriptor_offset = HEADER.size
    payload_offset = descriptor_offset + len(payloads) * DESCRIPTOR.size
    descriptors = []
    body = bytearray()
    for address, file_size, memory_size, flags, payload in payloads:
        descriptors.append(DESCRIPTOR.pack(address, file_size, memory_size, flags, payload_offset + len(body)))
        body.extend(payload)
    header = HEADER.pack(MAGIC, 1, len(payloads), entry, gp, descriptor_offset)
    output_path = Path(output_path)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_bytes(header + b"".join(descriptors) + body)
    return {
        "output": str(output_path),
        "segment_count": len(payloads),
        "entry_point": f"0x{entry:08X}",
        "global_pointer": f"0x{gp:08X}",
        "package_bytes": output_path.stat().st_size,
        "execution_ready": False,
        "warning": "B10P is a relocated guest-memory package, not a PSP emulator or playable 3DS build."
    }


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("report", type=Path, help="relocated-load-image-report.json")
    parser.add_argument("--out", type=Path, default=Path("ben10-runtime.b10p"))
    args = parser.parse_args()
    try:
        print(json.dumps(build_package(args.report, args.out), indent=2))
    except (OSError, ValueError, KeyError, TypeError, json.JSONDecodeError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
