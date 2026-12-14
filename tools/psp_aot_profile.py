"""Bounded profile-guided selection of generated translation units.

The profile is a sampled interpreter PC histogram, not GCC PGO data.
The input cannot add compiler switches or arbitrary paths.
"""
import re
from pathlib import Path
from psp_incremental import write_changed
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

REGISTRATION = re.compile(r"\bruntime\.register_generated_unit\(\s*(\d+)u,\s*0x([0-9a-fA-F]{8})u,\s*(\d+)u,")
def select_units(units, hits, limit=16, use_spans=False):
    if not hits:
        return []
    scores = Counter()
    for p in units:
        if not UNIT.fullmatch(p.name):
            continue
        source = p.read_text(encoding="utf-8")
        matched = {int(m[1] or m[2] or m[3],16) for m in LABEL.finditer(source)}
        if use_spans:
            registrations=list(REGISTRATION.finditer(source))
            if len(registrations)==1:
                reg=registrations[0]; bucket,base,span=int(reg[1]),int(reg[2],16),int(reg[3])
                if bucket==int(p.stem.rsplit("_",1)[1]) and 4<=span<=1048576 and span%4==0 and 0x08000000<=base<base+span<=0x0c000000 and matched and all(base<=pc<base+span for pc in matched):
                    matched.update(pc for pc in hits if base<=pc<base+span)
        score = sum(hits.get(pc,0) for pc in matched)
        if score:
            scores[p.name] = score
    return [name for name, _ in sorted(scores.items(), key=lambda pair:(-pair[1],pair[0]))[:limit]]

def prepare(generated, profile, digest, use_spans=False):
    selected = select_units(sorted(generated.glob("generated_unit_*.cpp")),read_profile(profile,digest),use_spans=use_spans)
    write_changed(generated / "generated_aot_hot.cmake","set(PSP_HOT_AOT_UNITS " + " ".join(selected) + ")\n")
    return selected
