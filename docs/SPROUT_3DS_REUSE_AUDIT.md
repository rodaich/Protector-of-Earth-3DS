# Sprout 3DS reuse audit

Date: 2026-12-06

Reference: https://github.com/Animalino5/Sprout
Reviewed ref: main
Reviewed repository license: MIT (Copyright (c) 2026 Lumi).

## Executive decision

Sprout is a small BASIC-to-C compiler and a 3DS homebrew runtime built around Citro2D, Citro3D, libctru, NDSP and RomFS. It is not a PSP emulator, Allegrex recompiler, PSP GE implementation, PRX loader or HLE kernel.

The useful contribution to this repository is its explicit 3DS build-tool preflight and its documented asset-to-RomFS pipeline. The first has been adapted into the Ben 10 ISO-to-3DSX workflow. The second is recorded as a future option only; it is not wired into the game runtime because Ben 10 currently uses PSP-specific R4M/R4S extraction, its own PICA200 texture decoder, and SD-card runtime paths. Converting those assets to Citro2D T3X would change formats and bypass the current PSP GE texture path.

No Sprout source code was copied. The workflow change is an independent adaptation of the build preflight idea, so no Sprout source attribution is required for that change. If source files are copied in a future change, retain the MIT copyright and license notice.

## Repository comparison

| Sprout component | Ben 10 project equivalent | Decision |
|---|---|---|
| BASIC lexer/parser/typechecker/C emitter | PSPRecomp Allegrex AOT pipeline | Not applicable; different source language and CPU |
| Citro2D drawing and sprite sheets | Custom PSP GE -> PICA200/Citro3D renderer | Do not replace or layer over the PSP renderer |
| NDSP PCM/WAV playback | Existing NDSP output queue and PSP audio HLE | No direct reuse; Sprout is a PCM player, not ATRAC3+ |
| PNG -> T3X and RomFS | R4M texture extraction, PSP texture decode, SD runtime files | Useful pattern for optional static assets only |
| build_3ds.sh tool discovery and validation | CMake + devkitPro workflow | Adapted as explicit preflight for ARM GCC/G++ and 3dsxtool |
| SMDH and 3DSX packaging | Existing ctr_create_3dsx, SMDH and makerom CIA targets | Existing pipeline is already more game-specific |

## Findings from Sprout

### Build pipeline

scripts/build_3ds.sh checks the devkitPro environment, resolves libctru, locates 3dsx.specs and 3dsxtool, then validates the resulting output. It also converts PNG to T3X with tex3ds, TTF to BCFNT with mkbcfnt, and bundles the resulting files into RomFS.

The Ben 10 workflow already uses the official devkitPro CMake toolchain, builds SMDH/CIA metadata, validates the CIA structure and checks that the 3DSX/ELF/CIA outputs exist. The gap was that 3dsxtool was not explicitly resolved before the expensive ISO extraction and AOT stages. The workflow now checks both ARM compiler binaries and locates 3dsxtool at the beginning, adding its directory to GITHUB_PATH. This turns a late opaque packaging failure into an early actionable error.

### Graphics runtime

Sprout initializes Citro3D before Citro2D, creates two screen targets and uses Citro2D sprite/text helpers. That is appropriate for a BASIC 2D runtime, but Ben 10 needs PSP GE state, primitive expansion, texture CLUT/swizzle, depth/blend/scissor behavior and ordered display lists. The existing direct Citro3D backend is the correct integration boundary.

Sprout's frame end calls C3D_FrameEnd(0); the Ben 10 backend deliberately uses explicit VBO cache flushes and C3D_FrameEnd(GX_CMDLIST_FLUSH) to avoid the full linear-heap flush path. Do not transplant Sprout's frame lifecycle into the PSP renderer.

### Audio runtime

Sprout configures NDSP channels for PCM16 at fixed sample rates and plays memory-resident WAV effects plus streamed PCM music. The Ben 10 project has a bounded PCM queue, a single-owner NDSP worker, queue/drop/occupancy metrics, and PSP HLE audio integration. Sprout does not provide ATRAC3+ decoding or PSP SAS semantics, so copying its audio code would not close the game's audio compatibility gap.

### Asset packaging

The T3X/RomFS pipeline is valuable for immutable app-owned UI assets. It is not compatible with the current Ben 10 guest texture path without a deliberate conversion boundary. PSP game textures must continue to be decoded according to PSP GU pixel formats, swizzle and CLUT rules, then uploaded to the existing PICA200 backend. Raw R4S audio payloads also must not be mislabeled as WAV or PCM simply because Sprout supports those formats.

A future optional RomFS package may hold non-guest resources such as a static debug font or app-owned UI art. It must not become a replacement for the user's ISO-derived guest filesystem or the runtime's PSP disc0:/ and ms0:/ mounts.

## Changes integrated

- Added an early workflow preflight for arm-none-eabi-gcc, arm-none-eabi-g++ and 3dsxtool.
- The workflow resolves 3dsxtool from PATH or under DEVKITPRO, fails with a clear GitHub Actions error if absent, and exports its directory to subsequent steps.
- No Sprout runtime, compiler, Citro2D renderer or audio code was copied.

## Validation boundary

This is a build-pipeline robustness improvement, not a gameplay feature. The native build and CIA validation workflows remain the authoritative gates. A successful 3DSX/CIA build still does not prove first boot, original menu, gameplay, PSP ATRAC3+ playback or New 3DS XL performance.

