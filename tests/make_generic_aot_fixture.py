#!/usr/bin/env python3
"""Construct a tiny original MIPS ELF; no game data."""
import struct
import sys
from pathlib import Path

base = 0x08804000
phoff, dataoff, moduleoff, stroff, shoff = 52, 0x100, 0x120, 0x160, 0x1a0
names = b"\0.shstrtab\0.text\0.rodata.sceModuleInfo\0"
data = bytearray(shoff + 4*40)
data[:16] = b"\x7fELF\x01\x01\x01" + bytes(9)
struct.pack_into("<HHIIIIIHHHHHH", data, 16, 2, 8, 1, base, phoff, shoff, 0, 52, 32, 1, 40, 4, 1)
struct.pack_into("<8I", data, phoff, 1, dataoff, base, base, 0x54, 0x54, 5, 16)
# v0 = 42; return to $ra (with architectural delay slot).
struct.pack_into("<4I", data, dataoff, 0x2402002a, 0x03e00008, 0, 0)
struct.pack_into("<HBB28s5I", data, moduleoff, 0, 1, 1, b"AotFixture", base+0x40, 0, 0, 0, 0)
data[stroff:stroff+len(names)] = names
def section(i, name, kind, flags, addr, off, size):
    struct.pack_into("<10I", data, shoff+40*i, name, kind, flags, addr, off, size, 0, 0, 4, 0)
section(1, 1, 3, 0, 0, stroff, len(names))
section(2, 11, 1, 6, base, dataoff, 16)
section(3, 17, 1, 2, base+moduleoff-dataoff, moduleoff, 52)
path = Path(sys.argv[1])
path.parent.mkdir(parents=True, exist_ok=True)
path.write_bytes(data)
