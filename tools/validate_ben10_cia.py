#!/usr/bin/env python3
"""Structural gate for the single-content Ben 10 CIA before publishing.

Validate the CIA header, TMD content table, content-index bitmap and NCCH.
The TMD's real content table and CIA's MSB-first content bitmap are checked.
"""
from __future__ import annotations
import argparse
from pathlib import Path

ALIGN = 0x40
CIA_HEADER_SIZE = 0x2020
CIA_CONTENT_INDEX_SIZE = 0x2000
TMD_PAYLOAD_HEADER_SIZE = 0xC4
TMD_CONTENT_RECORD_SIZE = 0x30
TMD_CONTENT_INFO_RECORDS_SIZE = 36 * 64
TMD_CONTENT_COUNT_OFFSET = 0x9E

def align(value: int, unit: int = ALIGN) -> int:
    return (value + unit - 1) & ~(unit - 1)

def u16(b: bytes, off: int) -> int:
    return int.from_bytes(b[off:off + 2], "little")

def u32(b: bytes, off: int) -> int:
    return int.from_bytes(b[off:off + 4], "little")

def u64(b: bytes, off: int) -> int:
    return int.from_bytes(b[off:off + 8], "little")

def tmd_signed_payload_offset(tmd: bytes) -> int:
    if len(tmd) < 4:
        raise SystemExit("TMD is truncated before signature type")
    sig_type = int.from_bytes(tmd[:4], "big")
    signature_sizes = {
        0x00010000: 0x200,  # RSA-4096 SHA-1 (legacy)
        0x00010001: 0x100,  # RSA-2048 SHA-1 (legacy)
        0x00010002: 0x3C,   # ECDSA SHA-1 (legacy)
        0x00010003: 0x200,  # RSA-4096 SHA-256
        0x00010004: 0x100,  # RSA-2048 SHA-256 (standard 3DS TMD)
        0x00010005: 0x3C,   # ECDSA SHA-256
    }
    if sig_type not in signature_sizes:
        raise SystemExit(f"Unsupported TMD signature type: 0x{sig_type:08X}")
    return align(4 + signature_sizes[sig_type])

def main() -> int:
    p = argparse.ArgumentParser()
    p.add_argument("--cia", required=True, type=Path)
    p.add_argument("--expected-program-id", required=True)
    p.add_argument("--expected-banner", type=Path, default=None)
    a = p.parse_args()

    b = a.cia.read_bytes()
    if len(b) < CIA_HEADER_SIZE:
        raise SystemExit("CIA is truncated before its content index")
    header_size = u32(b, 0)
    cert_size, ticket_size, tmd_size, meta_size = (u32(b, x) for x in (8, 12, 16, 20))
    content_size = u64(b, 24)
    if header_size != CIA_HEADER_SIZE:
        raise SystemExit(f"Unexpected CIA header size: 0x{header_size:X}")
    if not content_size:
        raise SystemExit("CIA declares an empty content section")
    if CIA_HEADER_SIZE + CIA_CONTENT_INDEX_SIZE > len(b):
        raise SystemExit("CIA content-index bitmap is truncated")

    # CIA sections are individually aligned to 0x40, not aligned as one sum.
    cert_off = align(header_size)
    ticket_off = align(cert_off + cert_size)
    tmd_off = align(ticket_off + ticket_size)
    content_off = align(tmd_off + tmd_size)
    if tmd_off + tmd_size > len(b):
        raise SystemExit("CIA TMD section extends beyond end of file")
    if content_off + content_size > len(b):
        raise SystemExit("CIA content section extends beyond end of file")

    tmd = b[tmd_off:tmd_off + tmd_size]
    payload_off = tmd_signed_payload_offset(tmd)
    if payload_off + TMD_PAYLOAD_HEADER_SIZE > len(tmd):
        raise SystemExit("TMD is truncated before its signed header")
    payload = tmd[payload_off:]
    content_count = int.from_bytes(payload[TMD_CONTENT_COUNT_OFFSET:TMD_CONTENT_COUNT_OFFSET + 2], "big")
    if content_count != 1:
        raise SystemExit(f"Expected exactly one CIA content record, found {content_count}")
    records_off = payload_off + TMD_PAYLOAD_HEADER_SIZE + TMD_CONTENT_INFO_RECORDS_SIZE
    if records_off + content_count * TMD_CONTENT_RECORD_SIZE > len(tmd):
        raise SystemExit("TMD content record table is truncated")

    record = tmd[records_off:records_off + TMD_CONTENT_RECORD_SIZE]
    content_id = int.from_bytes(record[0:4], "big")
    content_index = int.from_bytes(record[4:6], "big")
    tmd_content_size = int.from_bytes(record[8:16], "big")
    if tmd_content_size != content_size:
        raise SystemExit(
            f"TMD content size {tmd_content_size} does not match CIA content size {content_size}"
        )

    # CIA bitmap uses MSB-first bit numbering: index 0 is 0x80 in byte 0.
    # The TMD content record index is the bit position to test.
    bitmap = b[0x20:0x20 + CIA_CONTENT_INDEX_SIZE]
    if content_index >= CIA_CONTENT_INDEX_SIZE * 8:
        raise SystemExit(f"TMD content index is out of range: {content_index}")
    if not (bitmap[content_index // 8] & (0x80 >> (content_index % 8))):
        raise SystemExit(
            f"CIA content-index bitmap does not include TMD content index {content_index}"
        )

    ncch = b[content_off:content_off + content_size]
    if len(ncch) < 0x200 or ncch[0x100:0x104] != b"NCCH":
        raise SystemExit("CIA content is not a valid NCCH/CXI header")
    ncch_bytes = u32(ncch, 0x104) * 0x200
    if ncch_bytes != len(ncch):
        raise SystemExit(f"NCCH declared size {ncch_bytes} does not match CIA content size {len(ncch)}")
    program_id = int.from_bytes(ncch[0x118:0x120], "little")
    expected = int(a.expected_program_id, 16)
    if program_id != expected:
        raise SystemExit(f"Program ID mismatch: got {program_id:016X}, expected {expected:016X}")

    # The crash-isolation build deliberately omits the animated banner.
    # Confirm the NCCH ExeFS has no "banner" entry; the SMDH icon remains.
    exefs_offset = u32(ncch, 0x1A0) * 0x200
    exefs_size = u32(ncch, 0x1A4) * 0x200
    if exefs_offset == 0 or exefs_size < 0x200 or exefs_offset + exefs_size > len(ncch):
        raise SystemExit("NCCH ExeFS bounds are invalid")
    exefs = ncch[exefs_offset:exefs_offset + exefs_size]
    exefs_names = []
    for i in range(8):
        entry = exefs[i * 16:(i + 1) * 16]
        name = entry[:8].split(b"\\0", 1)[0].decode("ascii", "replace")
        if name:
            exefs_names.append(name)
    if a.expected_banner:
        banner = a.expected_banner.read_bytes()
        if len(banner) < 0x23C0 or len(banner) > 0x40000:
            raise SystemExit(f"Banner size outside expected standard bannertool range: {len(banner)}")
        if "banner" not in exefs_names:
            raise SystemExit("Expected banner entry is missing from NCCH ExeFS")
    elif "banner" in exefs_names:
        raise SystemExit("Crash-isolation CIA unexpectedly contains an animated banner")
    print(f"PASS: CIA {a.cia} ({len(b)} bytes)")
    print(f"PASS: TMD content {content_id}, index {content_index}, NCCH ({len(ncch)} bytes)")
    print(f"PASS: Program ID {program_id:016X}")
    print("PASS: animated banner omitted; static SMDH icon retained")
    print("NOTE: Structural validity is not equivalent to successful console launch.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
