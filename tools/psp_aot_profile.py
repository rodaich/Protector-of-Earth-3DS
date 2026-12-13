"""Bounded profile-guided selection of generated translation units.

The profile is a sampled interpreter PC histogram, not GCC PGO data.
The input cannot add compiler switches or arbitrary paths.
"""
import re
from pathlib import Path
from collections import Counter

PC = re.compile(r"([0-9a-fA-F]{8}) ([0-9]{1,10})")
UNIT = re.compile(r"generated_unit_[0-9]+\.cpp")
# Require a code label, never an arbitrary immediate constant.
LABEL = re.compile(r"\bcase\s+0x([0-9a-fA-F]{8})[uUlL]*\s*:|\bL_([0-9a-fA-F]{8})\s*:|\b(?:func|sub)_([0-9a-fA-F]{8})\s*\(")

def read_profile(path, digest):
    path = Path(path)
    try:
        if path.stat().st_size > 128 * 1024:
            return {}
        lines = path.read_text(encoding="ascii").splitlines()
        if lines[:2] != ["PSP_HOT_PC_V24", "boot_sha256=" + digest] or len(lines)>2050:
            return {}
        hits = {}
        for line in lines[2:]:
            m = PC.fullmatch(line)
            if not m:
                return {}
            pc, count = int(m[1],16), int(m[2])
            if not (0x08000000 <= pc < 0x0c000000 and pc%4==0 and 0<count<=0xffffffff) or pc in hits:
                return {}
            hits[pc] = count
        return hits
    except (OSError, UnicodeError, ValueError):
        return {}

def select_units(units, hits, limit=16):
    if not hits:
        return []
    scores = Counter()
    for p in units:
        if not UNIT.fullmatch(p.name):
            continue
        matched = {int(m[1] or m[2] or m[3],16) for m in LABEL.finditer(p.read_text(encoding="utf-8"))}
        score = sum(hits.get(pc,0) for pc in matched)
        if score:
            scores[p.name] = score
    return [name for name, _ in sorted(scores.items(), key=lambda pair:(-pair[1],pair[0]))[:limit]]

def prepare(generated, profile, digest):
    selected = select_units(sorted(generated.glob("generated_unit_*.cpp")),read_profile(profile,digest))
    (generated / "generated_aot_hot.cmake").write_text("set(PSP_HOT_AOT_UNITS " + " ".join(selected) + ")\n",encoding="ascii")
    return selected
