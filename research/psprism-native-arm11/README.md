# Experimental psprism direct ARM11 integration

This is a source-only research branch, not a stable builder release or a claim of 30/60 FPS. It investigates using psprism's direct ARM11 emitter with the established Protector of Earth runtime, original HLE, scheduler, GE/PICA200 renderer, original audio, and bottom-screen HUD. The original game files remain user-supplied inputs. No game executable, ISO, assets, original generated assembly or C++ bodies, game music or binaries are included here.

## Upstream and license

The direct ARM11 implementation is based on [psprism](https://github.com/anthonyhfm/psprism/tree/5bee4129098966a44c2122e820d2d7752cb0dcc2), Copyright (C) 2026 Anthony Hofmeister, GPL-3.0-or-later. Adapted files identify the upstream and modifications. See `LICENSE` for the GNU GPL v3 text, and [upstream LICENSING.md](https://github.com/anthonyhfm/psprism/blob/5bee4129098966a44c2122e820d2d7752cb0dcc2/LICENSING.md) for scope. The isolated source changes here retain that license; third-party project licenses still apply independently. The proprietary original game is not included or relicensed. This independent research is not affiliated with the game publisher or Nintendo.

## What is implemented

- The direct engine retains a separate psprism State layout with explicit checked GuestMemory callbacks, and a wire adapter preserving all GPR, FPR, HI/LO, PC, VFPU/control register bits. The existing registered import wrappers remain the authority for PSP kernel/HLE calls, thread transitions and original I/O.
- `prepare_helpers.py` isolates the pinned upstream helper namespace and appends checked memory callbacks without changing native State offsets. It accepts only locally generated native helpers.
- `patch_existing.py` prepares an isolated replacement runtime/registry/main/assembly without Refract's separate HLE. It removes previous generated guest units only for the alternative native target; established HLE and host trampoline registrations remain.
- `rebase_helpers.py` fixes module-relative instruction metadata in those generated native helpers: module load base `0x08804000` is not the physical RAM mapping base `0x08000000`. `validate_rebase.py` independently checks branch destinations, link addresses and VFPU PC metadata against locally relocated original words. It never replaces actual memory-address semantics (and rejects unfamiliar patterns).

Required inputs for these adapters are the pinned psprism sources, the project's original runtime source/build graph, and legally obtained game executable extracted locally by the builder. Generate source and compile in an isolated build directory. This is an experimental integration layer, **not** a drop-in executable or a finalized Windows builder; use the existing release for ordinary tests until strict parity and FPS gates pass.

## Verification on the original user-supplied game (2027-01-02)

- 236,253 executable instruction words matched between independent relocated-image readers, all 38,312 relocations accounted for.
- First isolated direct-native region: 131,339 native executions and independent original state/stack comparisons, zero mismatches. Clean combat rate 26.11 vs 26.31 Hz in Azahar; not promoted.
- Full direct candidate boot initially stopped at a wrong instruction address. Fixed 11,604 generated module-relative references across 58 native helper units. An independent decoder confirmed each corrected reference; zero mismatches.
- Actual full direct candidate then completed a 14,400 guest-vblank route in Azahar and reached the original playable Grand Canyon scene with the bottom Omnitrix HUD. 55,142,365 direct native entries, 47,353,255 checked helper steps and 1,301,724 import boundaries, no engine errors/interpreter execution. **Strict gameplay/frame/audio parity versus the current stable reference is not yet passing.** Diagnostic heavy-segment rate ~23.3 Hz; not a clean comparison and not hardware FPS.
- First 65,536 HLE imports traced through the original startup with identical grouped control and register signatures; focused lane trace confirmed the earliest VFPU difference was the sign of a zero, not a nonzero value. Subsequent gameplay divergence still requires investigation. This is a diagnostic prefix result, not full-game equivalence.

Do not enable this backend by default, remove the native guest resolution, or claim physical New Nintendo 3DS speed based on an emulator. Next work is to identify the first actual gameplay divergence, then profile native helper/bridge cost and compare isolated matched gameplay routes. The user's acceptance criterion remains original game semantics and sustained at least 30 FPS on New 3DS hardware, aiming at 60.
