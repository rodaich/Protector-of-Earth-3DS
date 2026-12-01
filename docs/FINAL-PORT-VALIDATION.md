# Final port validation gates — Ben 10 PSP2CTR

This document is the release gate for the five remaining compatibility areas.
It intentionally distinguishes **compiled**, **host-tested**, **game-data-tested**,
and **New 3DS XL verified**. Passing a CI compile is not a first boot.

## Evidence snapshot

- Branch: `builder/ben10-native-builder`
- Snapshot commit: `54b4a9fac208e121603cdf2ea74a9b23bb6f1219`
- Release Builder workflow: run `46717530338` — success.
- Windows Builder tests: run `46717545548` — success.
- PSPRecomp integration tests: run `46717546147` — success.
- Native reference runner workflow: run `46717530330` — success.
- The native CI job explicitly generates AOT from a pinned reference BOOT.BIN,
  not the user's local ISO. It proves ARM11/Citro3D compilation, not game boot.
- The Builder now creates a game-named 3DSX from the selected ISO's BOOT.BIN
  and writes SHA-256 provenance. It does not prove that the game reaches a scene.

## Gate 1 — 46 PSP imports

The static audit snapshot contains 195 imports: 136 same-library upstream
registration candidates, 7 local handlers, 6 title-specific P3P registrations
that cannot be reused blindly, and 46 without a same-library handler candidate.
The 46-item list is in `docs/ben10-hle-gap-backlog.md` and in the generated
`Ben10-HLE-Coverage.json`.

Required work before marking an import complete:

1. Confirm library + NID identity against the game's import stub, not just a
   global NID-name catalogue.
2. Inspect all call sites and record PSP register/stack ABI, pointer direction,
   structure size, thread/callback context, return values and error paths.
3. Implement stateful behavior; unknown imports must trap rather than return
   success without doing work.
4. Add deterministic host tests for success, invalid pointers, invalid IDs,
   state transitions and async completion.
5. Re-run the import audit against the exact BOOT.BIN and dynamically loaded
   PRXs. The current count excludes imports in modules loaded later.

Priority: ThreadMan/InterruptManager and ModuleMgr lifecycle first; then GE
list lifecycle, UMD/IoFileMgr async semantics, ATRAC3+ streaming, and finally
power/controller/stdio/utility. The two ThreadMan status-query handlers noted
in the backlog are compiled but still need call-site and runner validation.

**Not complete:** the 46 count is a static backlog, not evidence that these
imports are safe to stub or that all 46 have already been implemented.

## Gate 2 — Allegrex VFPU

The Builder emits `vfpu_opcode_inventory` in `ben10-builder-report.json`.
It scans executable PT_LOAD words from BOOT.BIN and classifies coarse Allegrex
VFPU instruction families (including COP2 transfers/branches, vector arithmetic,
prefixes, and VFPU load/store opcode ranges). It records PCs, primary-opcode
frequencies, family frequencies and the source SHA-256. This is a family-level
candidate inventory, not a full instruction disassembly: vector register
lanes, sizes, prefixes, swizzles, saturation and instruction semantics are not
decoded. The Builder also scans `.prx` files under `PSP_GAME`; encrypted or
non-ELF modules are listed as not inventoried with a reason.

The pinned PSPRecomp AOT code generator already contains explicit lowerings
for numerous VFPU operations, backed by the 128-lane VFPU state and source/
destination-prefix helpers in `AllegrexContext`. This is separate from the
portable `PspMachine` interpreter, whose integer core still rejects COP2/VFPU.
The Builder now parses generated AOT C++ for exact `rt.unsupported` traps and
records their PC, instruction word and mnemonic, including a VFPU/COP2-related
count. This identifies instructions the AOT generator did not lower in the
static CFG. It does not validate the semantics of instructions that were
lowered, and code outside the discovered CFG or in encrypted/dynamic modules
can remain unseen.

There is still no game-derived, mnemonic-level VFPU report from the user's
specific decrypted BOOT.BIN and all loaded PRXs, nor New 3DS XL validation of
those operations.

Required evidence:

- disassemble the exact decrypted game modules and collect opcode frequencies;
- compare the observed opcodes with the AOT translator and runtime semantics;
- test vector lane order, prefixes, saturation, swizzles, matrix operations,
  condition codes, constants, NaN/Inf and load/store alignment;
- fail AOT validation on any used unsupported or unverified VFPU opcode;
- preserve the report with the BOOT.BIN and PRX SHA-256 values.

Do not implement a guessed opcode subset and label it complete. The exact
instruction inventory must come from the user's selected executable/modules.

## Gate 3 — GE / PICA200 real-scene renderer

The repository has host tests for GE command decoding, memory addressing,
vertex decoding, primitive assembly, matrices, textures/CLUT, morphing,
transforms and the CPU geometry pipeline. CI also compiles the Citro3D backend.

Those tests do **not** validate a real Ben 10 gameplay scene. No captured,
reproducible BOOT.BIN-driven display-list trace with expected PSP reference
output is part of this snapshot.

Required evidence:

1. Capture representative title display lists from the actual game: boot/logo,
   menu, gameplay, animated character, textured environment, effects and HUD.
2. Store privacy-safe/minimal command traces and resource hashes (not copyrighted
   game assets) as regression fixtures.
3. Compare PSP reference captures against the 3DS renderer for transforms,
   clipping, depth, blend, texture formats, CLUT, skin/morph and alpha behavior.
4. Run the same scenes on New 3DS XL and record frame time, dropped frames,
   memory use and GPU errors.
5. Apply the agreed performance budget: stable minimum 30 FPS target, with
   reduced internal resolution/effects/texture quality where necessary.

**Not complete:** CPU unit tests and a successful Citro3D link are not real-scene
renderer validation.

## Gate 4 — Audio and dynamic modules

The reusable upstream HLE registration includes audio modules, but the backlog
still lists 11 unmatched `sceAtrac3plus` imports. There is no evidence yet that
Ben 10's actual ATRAC3+ streams decode, loop, refill and synchronize correctly
on the 3DS audio backend.

Required audio evidence:

- identify the exact stream/container format and all game call sequences;
- implement ATRAC3+ decode/stream buffer state, second-buffer handling,
  loop count/status, remaining frames and error reporting;
- connect decoded PCM to the 3DS NDSP mixer with correct sample rate,
  channel count, buffering and latency;
- validate music, effects, pause/resume, scene transitions and long playback.

ModuleMgr is deliberately excluded from the reusable P3P3DS core because its
implementation has a Persona 3-specific module whitelist. Ben 10 needs a
title-neutral PRX lifecycle: load from ISO/VFS, allocate and map segments,
apply relocations, resolve exports/imports, invoke module start/stop, unload,
and preserve module IDs and errors. Audit imports from every PRX as it loads.

**Not complete:** registering generic audio HLE modules or linking NDSP does
not prove ATRAC3+ playback; compiling the core does not prove module startup.

## Gate 5 — load base and first boot on New 3DS XL

The configured load base `0x08804000` is explicitly provisional. The Builder
must not silently treat it as verified. Validate it against the PRX segment
layout, relocation targets, entry point, memory reservations and all generated
AOT address references. Add a relocation/AOT consistency test that fails if
the selected base differs between PSPRecomp, loader and runtime.

First-boot procedure (physical console required):

1. Build from the user's own ULUS10307 ISO and retain
   `native-build-provenance.json`.
2. Verify the SD-card ISO SHA-256 exactly matches the provenance report.
3. Install the 3DSX under `/3ds/Ben10-Protector-of-Earth/` (or install a CIA
   only after its metadata and packaging have a separate review).
4. Launch on a New Nintendo 3DS XL with Luma3DS and capture the first screen,
   diagnostic log, fault PC/opcode, memory map and frame timing.
5. Confirm boot, title/menu, gameplay transition, controls, audio and a
   representative scene; repeat after cold boot.
6. Mark `first_boot_verified` only with the console model, Luma version,
   build SHA-256, ISO SHA-256, test date and evidence attached to the release.

**Not complete:** a CI runner build or a harness screen is not a game first boot.
The user-selected ISO is not available to GitHub CI, and a remote build system
cannot operate the user's physical console.

## Release decision

Current status: **pre-alpha / not yet playable-verified**.

The following are proven in CI: Python tooling/tests, PRX loader tests, static
HLE audit tests, host GE unit tests, PSPRecomp integration build, and an ARM11
reference AOT + Citro3D compile. The following remain unproven: all 46 import
semantics, game-used VFPU coverage, real-scene GE rendering, ATRAC3+ playback,
dynamic PRX lifecycle, final load base, and first boot/gameplay on New 3DS XL.

Do not publish a "playable" or "completed" release until all five gates have
positive evidence.