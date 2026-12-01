# PPSSPP compatibility study

## Upstream reference

- Project: https://github.com/hrydgard/ppsspp
- Reviewed revision: `f4587dd0b00d3b4352bb170ea463078542e50696`
- Relevant implementation areas: `Core/ELF/ElfReader.cpp`, `Core/ELF/PSPElfTypes.h`,
  `Core/MIPS/MIPS.cpp`, `Core/MIPS/MIPSTables.cpp`, `Core/HLE/sceGe.cpp`, and
  `Core/HLE/sceIo.cpp`.
- PPSSPP source files identify their code as GNU GPL version 2.0 or later.

## Work applied to this repository

`tools/psp_prx_loader.py` now recognizes both relocation storage layouts used by
the PSP loader:

- `SHT_PSP_REL` records in an ELF section table;
- `PT_PSPREL1` records in program headers when the ELF has no section table.

The loader snapshots relocation source words before patching, supports the PSP
HI16-to-next-LO16/R_MIPS_16 pairing pattern (including multiple HI16 records
sharing one low relocation), uses the relative segment declared by each
relocation, and reports HI16/LO16 segment mismatches as diagnostics. This
behavior was cross-checked against PPSSPP's `ElfReader::LoadRelocations()`
and segment relocation discovery.

`PT_PSPREL2` now has a separate bounded decoder. It handles the lookup tables,
packed flag/segment/type fields, compact and extended offsets, absolute offset
commands, and the stateful HI16 low-part modes. It is kept separate from the
ordinary 8-byte REL1 parser so malformed compressed streams cannot be mistaken
for fixed-size relocation records. The decoder is still at an early validation
stage and needs comparison against a larger corpus of real PSP PRX files.

Automated tests cover section-based relocations, segment-based `PT_PSPREL1`,
multiple HI16 records sharing a LO16, a compressed `PT_PSPREL2` relocation,
and truncated REL2 input.

## Reuse boundaries

PPSSPP is a full PSP emulator, not a small drop-in library. Its CPU interpreter,
VFPU, kernel scheduler, file system, GE, audio and timing systems depend on a
large emulator-wide architecture. Copying isolated source files into this
project would not make them buildable or correct on ARM11/PICA200. The current
approach is to use PPSSPP as a behavioral reference and port narrowly scoped
algorithms behind this project's existing interfaces.

No PPSSPP implementation source file was copied into this change. If future
work copies or adapts PPSSPP code, the exact files, copyright headers and
applicable GPL-2.0-or-later licensing obligations must be preserved and the
repository's overall distribution licensing reviewed before merging.

## Next PPSSPP-informed engineering steps

1. Expand `PT_PSPREL2` tests to cover extended offsets and HI16 low-part reuse.
2. Compare the PRX loader against a corpus of legally extracted PSP ELF/PRX
   files, including relocation counts and patched-word snapshots.
3. Use PPSSPP's HLE module/NID tables to cross-check import inventories, but
   implement only the Ben 10 imports observed in the user's own executable.
4. Use `sceGe` and GPU command handling as behavioral references for a
   deliberately small GE-to-Citro3D/PICA200 compatibility layer.
5. Use the MIPS interpreter tables as a coverage checklist for Allegrex
   instruction disassembly, including VFPU separately from integer opcodes.

These steps improve loader and runtime compatibility. They do not by themselves
establish that Ben 10 boots or that its levels, rendering, audio and gameplay
work on Nintendo 3DS.
