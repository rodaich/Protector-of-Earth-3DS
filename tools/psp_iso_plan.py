"""Offline ISO9660 resource read plan (addresses only, never copies assets)."""
from collections import Counter
from pathlib import Path
import struct

BLOCK = 32768
SECTOR = 2048
LIMIT = 16
MAX_DIR = 8 * 1024 * 1024
MAX_RECORDS = 100000

def metadata_candidates(iso):
    size = iso.stat().st_size
    scores = Counter()
    seen = set()
    with iso.open("rb") as f:
        f.seek(16 * SECTOR)
        pvd = f.read(SECTOR)
        if len(pvd) != SECTOR or pvd[:6] != b"\x01CD001":
            return scores
        def extent(record):
            lba, length = struct.unpack_from("<I", record, 2)[0], struct.unpack_from("<I", record, 10)[0]
            return lba * SECTOR, length
        pending = [(*extent(pvd[156:190]), 0)]
        records = 0
        while pending and records < MAX_RECORDS:
            offset, length, depth = pending.pop()
            if depth > 32 or (offset, length) in seen or not 0 < length <= MAX_DIR or offset + length > size:
                continue
            seen.add((offset, length))
            f.seek(offset)
            data = f.read(length)
            pos = 0
            while pos < len(data) and records < MAX_RECORDS:
                n = data[pos]
                if n == 0:
                    pos = (pos // SECTOR + 1) * SECTOR
                    continue
                if n < 34 or pos + n > len(data) or pos % SECTOR + n > SECTOR:
                    break
                rec = data[pos:pos+n]
                pos += n
                records += 1
                if not rec[32] or 33 + rec[32] > n or rec[33:34] in (b"\x00", b"\x01"):
                    continue
                base, count = extent(rec)
                if not count or base + count > size:
                    continue
                if rec[25] & 2:
                    pending.append((base, count, depth + 1))
                elif count <= 128 * 1024:
                    # Prefer shared sectors containing multiple small files.
                    for block in range(base // BLOCK, (base + count - 1) // BLOCK + 1):
                        scores[block] += 1
    return scores

def trace_candidates(path, size, boot_sha):
    if not path.is_file() or path.stat().st_size > 65536:
        return Counter()
    try:
        lines = path.read_text(encoding="ascii").splitlines()
        if lines[:3] != ["PSP_ISO_TRACE_V6", f"iso_size={size}", f"boot_sha256={boot_sha}"]:
            return Counter()
        scores = Counter()
        for line in lines[3:]:
            b, count = map(int, line.split())
            if 0 <= b <= (size - 1) // BLOCK and 2 <= count <= 65535:
                scores[b] = max(scores[b], count)
        return scores
    except (OSError, ValueError, UnicodeError):
        return Counter()

def build_plan(iso, boot_sha, trace_path=None):
    size = iso.stat().st_size
    trace = trace_candidates(trace_path or iso.with_name("iso-read-trace.txt"), size, boot_sha)
    scores = trace or metadata_candidates(iso)
    blocks = sorted(b for b, _ in sorted(scores.items(), key=lambda kv: (-kv[1], kv[0]))[:LIMIT])
    return blocks, "trace" if trace else "metadata" if blocks else "empty"

def write_header(path, blocks, size):
    # This header contains no game bytes; the runtime reads its own ISO.
    values = ", ".join(str(b) + "ull" for b in blocks) or "0ull"
    from psp_incremental import write_changed
    write_changed(path,
        "#pragma once\n#include <cstddef>\n#include <cstdint>\n"
        f"inline constexpr std::uint64_t kIsoPlanSize={size}ull;\n"
        f"inline constexpr std::uint64_t kIsoPlanBlocks[]={{ {values} }};\n"
        f"inline constexpr std::size_t kIsoPlanCount={len(blocks)}u;\n")
