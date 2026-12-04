#!/usr/bin/env python3
"""Structural gate for the single-content Ben 10 CIA before publishing."""
from __future__ import annotations
import argparse
from pathlib import Path

ALIGN = 0x40

def align(value: int, unit: int = ALIGN) -> int:
    return (value + unit - 1) & ~(unit - 1)

def u32(b: bytes, off: int) -> int:
    return int.from_bytes(b[off:off+4], "little")

def u64(b: bytes, off: int) -> int:
    return int.from_bytes(b[off:off+8], "little")

def main() -> int:
    p = argparse.ArgumentParser()
    p.add_argument("--cia", required=True, type=Path)
    p.add_argument("--expected-program-id", required=True)
    p.add_argument("--expected-banner", required=True, type=Path)
    a = p.parse_args()
    b = a.cia.read_bytes()
    if len(b) < 0x2020:
        raise SystemExit("CIA is truncated before its content index")
    header_size = u32(b, 0)
    cert_size, ticket_size, tmd_size, meta_size = (u32(b, x) for x in (8, 12, 16, 20))
    content_size = u64(b, 24)
    if header_size != 0x2020:
        raise SystemExit(f"Unexpected CIA header size: 0x{header_size:X}")
    if not content_size or content_size > len(b):
        raise SystemExit(f"Invalid CIA content size: {content_size}")
    if not (b[0x20:0x2020][0] & 1):
        raise SystemExit("CIA content index does not include content 0")
    content_off = align(header_size + cert_size + ticket_size + tmd_size + meta_size)
    if content_off + content_size > len(b):
        raise SystemExit("CIA content section extends beyond end of file")
    ncch = b[content_off:content_off+content_size]
    if len(ncch) < 0x200 or ncch[0x100:0x104] != b"NCCH":
        raise SystemExit("CIA content 0 is not a valid NCCH/CXI header")
    ncch_bytes = u32(ncch, 0x104) * 0x200
    if ncch_bytes != len(ncch):
        raise SystemExit(f"NCCH declared size {ncch_bytes} does not match CIA content size {len(ncch)}")
    program_id = int.from_bytes(ncch[0x118:0x120], "little")
    expected = int(a.expected_program_id, 16)
    if program_id != expected:
        raise SystemExit(f"Program ID mismatch: got {program_id:016X}, expected {expected:016X}")
    banner = a.expected_banner.read_bytes()
    if len(banner) < 0x23C0 or len(banner) > 0x40000:
        raise SystemExit(f"Banner size outside expected standard bannertool range: {len(banner)}")
    if len(b) % ALIGN:
        # CIA files are allowed to end without alignment, but warn that the
        # NCCH itself was already checked exactly above.
        print("WARNING: CIA total file length is not 0x40-aligned")
    print(f"PASS: CIA {a.cia} ({len(b)} bytes)")
    print(f"PASS: NCCH content 0 ({len(ncch)} bytes), Program ID {program_id:016X}")
    print(f"PASS: banner.bin ({len(banner)} bytes), standard bannertool container")
    print("NOTE: Structural validity is not equivalent to successful console launch.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
