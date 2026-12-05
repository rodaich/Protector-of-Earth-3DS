# Ben 10: Protector of Earth — ULUS10307 profile

This directory is the title-specific integration boundary for the native New 3DS port.
The reusable Allegrex decoder, ELF/PRX loader, PSP relocation application and AOT
code generator come from the pinned MIT-licensed PSPRecomp submodule.

## Current inputs and findings

- Disc ID: ULUS10307
- Executable candidate: PSP_GAME/SYSDIR/BOOT.BIN
- ELF type: ET_SCE_PRX (0xFFA0)
- Architecture: ELF32 little-endian MIPS/Allegrex
- Reported relocation tables: 38,312 entries (inventory from the prototype branch)
- Imports: 23 libraries, 195 function imports in the prototype audit
- EBOOT.BIN: ~PSP container; this Builder does not decrypt it

BOOT.BIN is the current AOT input candidate because it is already an ELF PRX.
PSPRecomp's ELF loader supports PSP ET_SCE_PRX, loads segments at a selected base
and applies PSP relocation records before CFG/AOT analysis. This still needs
validation on the actual ULUS10307 image with the pinned PSPRecomp build.

## Exploratory AOT

Initialize the submodule, configure with the local BOOT.BIN and build:

    git submodule update --init --recursive
    cmake -S . -B build -DBEN10_BOOT_ELF="C:/path/to/PSP_GAME/SYSDIR/BOOT.BIN"
    cmake --build build --target ben10_aot --config Release

The initial load base 0x08804000 is PSPRecomp's generic default, not yet a
Ben 10 runtime-verified address. Generated AOT is exploratory until the same
base is used by the 3DS runtime and relocation/import checks pass.

## Not yet implemented

- Ben 10-specific bootstrap and PSP HLE bindings for all imports
- verified PRX load/memory layout and runtime module initialization
- Ben 10 input mapping and gameplay state
- GE/Citro3D validation against actual Ben 10 display lists
- top-screen gameplay and bottom-screen health/energy/Omnitrix UI
- game-specific asset conversion and runtime loading
- final 3DS executable, SMDH/banner metadata and CIA packaging

Do not reuse sdk/patches.txt from P3P3DS-Builder: it contains Persona 3 addresses.
The Builder intentionally excludes it from the Ben 10 SDK import.
