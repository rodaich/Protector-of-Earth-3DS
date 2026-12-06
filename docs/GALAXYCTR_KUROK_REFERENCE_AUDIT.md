# GalaxyCTR and Kurok reference audit for Ben10 PSP2CTR

Date: 2026-12-06
Target: `rodaich/Protector-of-Earth-3DS`, New Nintendo 3DS XL

## Executive findings

GalaxyCTR is the more useful engineering reference for the Ben10 port than Kurok. It is a native New-3DS port of Super Mario Galaxy built from the Petari Wii decompilation, not an emulator and not a PSP binary recompiler. Its architecture therefore cannot be copied wholesale, but its host/platform separation, PICA200 rendering strategy, resource preconversion, bounded graphics memory, GPU diagnostics, timing instrumentation and audio/thread lifecycle patterns are directly useful.

Kurok3DS.zip was also inspected. The archive contains a compiled `Kurok.3dsx` (700,316 bytes), `Kurok.elf` (5,465,476 bytes), `Kurok.smdh`, Quake runtime data (`progs.dat`, WAD, CFG, DEM files) and sound assets. It contains no C/C++ source, headers, build scripts, or technical documentation. It is therefore a runnable reference package, not a source implementation we can safely port from. The ELF can be used for binary metadata/symbol/string investigation, but it cannot provide a clean, maintainable source-level implementation.

## Source repositories and license notes

- GalaxyCTR: https://github.com/Im-Monee/galaxyctr-beta
- GalaxyCTR design: `docs/DETAILS.md`
- GalaxyCTR graphics constraints: `platform/3ds/HARDWARE_LIMITS.md`
- GalaxyCTR hardware host: `platform/3ds/host/`
- GalaxyCTR native PICA renderer: `platform/3ds/gx/`
- GalaxyCTR Wii SDK replacements: `platform/3ds/rvl/`
- Kurok: https://github.com/TheMrIron2/kurok
- ctrQuake: https://github.com/masterfeizz/ctrQuake

GalaxyCTR identifies its own platform code as MIT and the Petari code as CC0. This audit records design findings and does not copy GalaxyCTR implementation files into Ben10. Any later source reuse must preserve the applicable license and notices. Kurok/Quake-derived code also requires file-level license review before copying.

## What GalaxyCTR does differently

### 1. Native port based on decompilation, not emulation

GalaxyCTR compiles the game's decompiled C++ logic for ARM11. It does not execute Wii machine code or interpret Wii GPU commands at runtime. It makes 3DS-specific branches in the decompiled game and replaces Wii SDK services.

Ben10's current approach is different and must remain so: static AOT recompilation of PSP Allegrex code plus PSP HLE services and PSP GE translation. GalaxyCTR does not contain an Allegrex CPU backend, PSP imports, PSP module loader, VFPU, PSP EDRAM or PSP GE implementation. It cannot replace those missing pieces.

### 2. Explicit game/host boundary

GalaxyCTR separates:
- game world: decompiled game, Wii SDK replacement layer and native renderer;
- host world: libctru/Citro3D graphics, audio, file I/O, threads, input and diagnostics;
- one narrow C header boundary between game and host.

It also deliberately separates compiler ABI conventions for the decompiled game from normal 3DS homebrew ABI flags. This prevents subtle structure/enum/wchar mismatches.

**Ben10 action:** formalize the equivalent boundary between PSP guest state/HLE and 3DS host services. PSP imports should preserve PSP-visible semantics and state; host adapters should own HID, NDSP, filesystem, clocks and Citro3D. Do not let a PSP HLE service directly depend on unrelated Citro3D state.

### 3. Graphics: precompute static work; keep runtime submission native

GalaxyCTR's key renderer lesson is not a generic GX command interpreter. It converts static model data on the PC into 3DS-ready `.n3d` resources:
- vertex formats are decoded/prepared offline;
- material TEV configurations are compiled into the PICA200's limited combiner stages;
- native model draws use Citro3D and shaders;
- CPU clipping/subdivision handles geometry that the PICA cannot safely clip or project;
- particles/layouts use specialized paths.

The project explicitly rejected a CPU GX command interpreter because it was too slow. Its PICA renderer documents hard limits: six combiner stages, three texture units, no indirect texture stage and no depth-buffer-as-texture. Unsupported effects are approximated or omitted deliberately and documented.

**Ben10 action:** retain the PSP GE-to-PICA path, but move invariant work out of per-frame execution wherever PSP semantics permit:
- cache decoded vertex/index/texture representations by guest address + content/version;
- preconvert texture swizzles, CLUTs and static vertex layouts at load time;
- compile/lookup combiner and blend/depth state variants rather than rebuilding identical state each draw;
- batch only commands whose ordering and GE synchronization semantics are proven safe;
- implement clipping/coordinate conversion before Citro3D submission when PICA behavior differs;
- document unsupported GE features and add explicit diagnostic test scenes.

Do not copy GalaxyCTR's GX-to-PICA mapping tables as PSP GE mappings: Wii GX and PSP GE have different command/state models.

### 4. Graphics memory and GPU failure diagnostics

GalaxyCTR's `host/gfx.c` uses linear-memory vertex/index arenas, separates persistent model vertices from transient per-frame data, reserves space for UI/2D draws, tracks dirty ranges and flushes cache before GPU reads. It limits index windows to 16-bit addressability and changes arena sizes for low-memory systems.

It records per-frame draw/index/transient counts, GPU wait/draw time, command-buffer usage and dropped draws. When the GPU stalls, it can save the submitted PICA command buffer and queue/register diagnostics to SD. Optional draw-group diagnostics narrow a hang to a small group of draws.

**Ben10 action (high value):**
- make GE batch and vertex/index memory budgets explicit and bounded;
- separate persistent decoded guest resources from transient frame geometry;
- reserve space for HUD/diagnostics;
- record bytes/vertices/indices/high-water marks and dropped work;
- track cache flush ranges and GPU wait/present timings;
- add an opt-in PICA command-buffer capture/stall report;
- never silently drop draws without incrementing a reason-specific counter.

This is especially relevant because Ben10 has previously shown high draw/vertex counts with no confirmed visible frame. A command-buffer capture and per-draw identifiers would help isolate the first bad submission.

### 5. CPU clipping and shader completeness

GalaxyCTR documents real-hardware PICA issues that emulators did not expose: shaders must write every output component on every path; near-plane clipping is limited; projected texture coordinates on some texture units require CPU subdivision to avoid warping. Its native renderer culls whole objects and clips/subdivides only when required.

**Ben10 action:** audit every PSP GE shader output path, especially position, color and texture varyings. Add a diagnostic test matrix for viewport/scissor, near-plane crossing, perspective-correct UV, depth and texture-unit combinations. Use CPU clipping/subdivision only for the exact GE cases where hardware behavior requires it, not indiscriminately.

### 6. Audio: producer/consumer boundary, linear buffers, cache

GalaxyCTR's `host/audio.c` uses three linear-memory stereo PCM16 slots. The game-side audio interface fills a free slot; the NDSP callback only manages slot availability and does not read mutable game memory. The host flushes the data cache before queueing the buffer, configures NDSP channel format/rate/interpolation, and logs queued buffers and peaks. It explicitly requires `sdmc:/3ds/dspfirm.cdc`.

Its Wii DSP replacement (`rvl/dsp.cpp`) emulates the DSP mailbox protocol and performs channel mixing on CPU, including AFC ADPCM decoding, PCM16, oscillators, resampling, looping and volume ramps. This is not PSP ATRAC/SAS emulation, but it demonstrates the distinction between guest audio semantics/mixing and host PCM delivery.

**Ben10 action:** keep PSP SAS/ATRAC/MPEG decoding in the PSP HLE layer. Keep NDSP as a PCM sink only. Use linear buffers, explicit cache flush, bounded slots/queue, and callback code that never reads guest memory or blocks. Add a known PCM test tone before debugging game audio. Compare the existing Ben10 NDSP queue against GalaxyCTR's slot lifecycle; do not replace the existing bounded queue without hardware measurements.

### 7. Threading and interrupt semantics

GalaxyCTR maps Wii game threads to 3DS threads but serializes game execution through its own Wii-style scheduler: run queues, wait queues, suspension, priority inheritance and semaphore baton handoff ensure only one game thread executes at a time, like the Wii's single core. Host timer/retrace/I/O/audio threads only raise pending interrupt bits; game interrupt handlers run when guest-side interrupt rules permit.

It uses a separate core thread only when CPU time is granted, and refuses that path if `APT_SetAppCpuTimeLimit(30)` fails. The worker does not touch mutable game state.

**Ben10 action:** preserve PSP ThreadMan semantics rather than transplanting Wii OSThread scheduling. But adopt the principle that host worker threads should not mutate guest CPU/memory state; they should publish bounded completion records and let the emulation thread consume them. Treat core affinity/time permissions as optional capabilities. For the current startup issue, keep GE synchronous until `hle-ge-renderer-complete` and `first-frame-ready` are confirmed. Do not depend on core 2 in the .3dsx path.

### 8. Timing and profiling

GalaxyCTR's `SysTimer3DS.hpp` and renderer record detailed phase timings for game update, collision, audio, interrupt handling, GPU wait, draw submission and frame completion. Its public beta targets 30 FPS and admits that demanding scenes still run below target.

**Ben10 action:** instrument stages separately:
- AOT guest instruction/function execution;
- HLE imports by module/NID;
- GE queue processing and batch preparation;
- CPU geometry/texture work;
- Citro3D command submission;
- GPU wait and VBlank/present;
- audio mix/output;
- SD/ISO reads.

Report measured FPS only after real device frames. Keep the project's 60 FPS target and 30 FPS floor as goals, not assumed performance.

### 9. Asset conversion and builder architecture

GalaxyCTR converts the disc's assets on the PC and stores 3DS-ready resources on SD. Its docs explain that SD reads are slow and expensive; it versions converted formats and only reconverts affected resources on update. The builder is a separate desktop program with progress steps, install guide, update checks and retained user settings.

**Ben10 action:** for PSP assets that are static and can be identified safely, add offline conversion/cache stages to the builder (texture formats, CLUT expansion where appropriate, vertex/index decode, audio container inspection). Keep guest-visible memory addresses and PSP semantics intact. Version every generated cache and verify source hashes. Do not replace runtime ISO access for files whose dynamic behavior or exact PSP file semantics matter.

## Prioritized integration plan for Ben10

### P0 — startup and first visible frame
1. Keep `BEN10_GE_WORKER_MODE=0` for the .3dsx test.
2. Ensure boot logs explicitly show `ge-worker-disabled`, then `hle-ge-renderer-complete`.
3. Add a host-only PICA clear + known triangle test before guest GE traffic.
4. Capture first GE command list, command count, first primitive, framebuffer address/format, cache flush and presentation status.
5. Add a watchdog that reports last completed boot/render stage without hanging the console.

### P1 — renderer observability and bounded resources
1. Persistent/transient resource arenas with explicit limits and high-water marks.
2. Per-draw IDs, GE command-range, primitive/state snapshot and submit result.
3. Reason-specific counters for rejected/unsupported commands and resource exhaustion.
4. Optional command-buffer capture on GPU stall.
5. CPU clipping/shader output audit on physical New 3DS XL.

### P2 — PSP host-service correctness
1. Compare `sceCtrl` semantics with the game call sites; test press/release edges, held buttons, analog range/dead zones and sampling modes.
2. Validate NDSP with a PCM test tone; measure queue depth, underruns, dropped chunks and cache flushes.
3. Audit ThreadMan wait/signal/alarm/cancel behavior and interrupt dispatch; host workers must not mutate guest state.
4. Add per-NID call count, return value and timing summaries to the diagnostic report.

### P3 — offline optimization and performance
1. Identify repeated immutable PSP texture/vertex decodes and cache them by guest address/content generation.
2. Convert only safe static resources in the PC builder; preserve runtime semantics for dynamic resources.
3. Profile CPU and GPU separately before batching or lowering fidelity.
4. Apply adaptive resolution/visual concessions only after measured bottlenecks are known.

## What must not be transplanted

- GalaxyCTR's Wii GX renderer or TEV compiler as a PSP GE implementation.
- Its Wii DSP mailbox/AFC mixer as a replacement for PSP SAS/ATRAC3plus.
- Its OSThread scheduler as a replacement for PSP ThreadMan.
- Its native game code or Petari-specific ABI shims.
- Its 30 FPS target as a reason to change Ben10's 60/30 target.
- Kurok's compiled game assets or binary as a source of reusable runtime code.

## Kurok3DS.zip inspection result

The attached archive contains only compiled application outputs and Quake game data/assets. No source files or build scripts were present. The included executable sizes are recorded above. Because no source was supplied, no Kurok implementation was copied or ported. If deeper reverse engineering is later needed, it should focus on ELF metadata, imported 3DS services, symbols (if present), and binary strings, and remain separate from the maintainable source implementation.

## Verification boundary

This audit is a source-level design comparison. It does not claim any GalaxyCTR code has been integrated into Ben10, that a new Ben10 build was generated, or that the console has reached gameplay. The immediate device evidence still ends at `ge-worker-create`; the synchronous-path build must be tested to confirm it gets past renderer construction.
