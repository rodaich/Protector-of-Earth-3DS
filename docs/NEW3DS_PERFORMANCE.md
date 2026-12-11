# New Nintendo 3DS — PSPRecomp experiment

Base: `73469b9fc63a6e44f50ed8b43b04961a9400509e` (media/progression diagnostics).
This branch is independent. Do not merge until accuracy and performance meet acceptance gates. Old 3DS optimization is out of scope.

## CPU affinity and documented constraints

- ARM11 CPU 0: main game/runtime loop. Available to normal apps.
- ARM11 CPU 1: system services share this core; use `APT_SetAppCpuTimeLimit(30)` and a single audio worker when allowed. This is not an exclusive core.
- ARM11 CPU 2: New 3DS application access is conditional on the kernel capability mask in the NCCH exheader (0x2000); homebrew loader policy can restrict it. The existing Ctr3dsThreadPlatform requests this core for GE work when available. Keep its safe fallback.
- ARM11 CPU 3: unavailable to normal applications under documented libctru restrictions; do not patch the kernel or assume it is accessible.
- Request high clock/L2 via existing `osSetSpeedupEnable(true)`; verify model and actual affinity in `boot-report.txt` (new3ds-platform / new3ds-core-probe). Requested affinity is not proof of actual execution. An Azahar result is not proof of physical-console access.

References:
- https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/thread.h
- https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/services/apt.h
- https://github.com/devkitPro/libctru/blob/master/libctru/include/3ds/os.h
- https://www.3dbrew.org/wiki/NCCH/Extended_Header
- https://www.3dbrew.org/wiki/Multi-threading
- https://www.3dbrew.org/wiki/Hardware

## Implemented first experiment
Use existing PSPRecomp AOT generation, existing HLE and hash-checked runtime selection, existing GE/PICA backend, existing NDSP output and existing ATRAC/H264 decoders. AOT consumes the owner-supplied BOOT.BIN only in the isolated runner; no game-derived generated source, ROM or executable is published. Three profiles run on separate equivalently configured runners (Azahar 2127.1, explicit New 3DS setting, original ISO, identical replay).

| Profile | Guest CPU | Graphics |
|---|---|---|
| interpreter | Allegrex interpreter | EDRAM/scanout |
| aot-scanout | native ARM11 AOT plus fallback | EDRAM/scanout |
| aot-pica | native ARM11 AOT plus fallback | GE to PICA200 |

Measure the same playable interval. Discard startup/menu/loading samples for combat comparison. Log ISO/BOOT hashes, model, affinity, guest and presented frame rates (x100), PCM/drop counts, scanouts and replay results. Host/emulator throughput cannot be interpreted as physical New3DS FPS. Verify the actual AOT backend and native rendering selected; do not count fallback as AOT success. Screenshots, input flags and audio decode counts are evidence, not proof of progression/boss/transformation or audible correctness.

## Follow-up architecture, after baseline measurements
1. Game thread owns PSP memory, scheduler, HLE state. No parallel mutation of guest state.
2. Audio: the existing NDSP PCM queue worker is not yet proof of off-thread ATRAC decoding. Move heavy decode into a bounded producer/consumer queue; retain timestamp ordering, mixing and lifecycle; measure underruns and latency.
3. Render: submit immutable GE batches to the core-2 worker when allowed; keep guest synchronization, command boundaries and GPU ownership correct. If denied, use the safe main-core path. Avoid cross-thread Citro3D context changes.
4. ISO reads: bounded block/LRU cache and sequential prefetch, measured hit/miss/read latency, eviction and available heap. Same read bytes and seek semantics. Do not load the entire ISO in RAM. Compare cached/uncached separately.
5. VFPU: benchmark scalar native ARM11 VFP paths and optimize only equivalence-tested operations (prefix/swizzle, masks, matrix math, NaNs, rounding, signed zero); do not assume NEON on ARM11.
6. Hardware New 3DS, stock supported loader: verify affinity and speed mode, frame pacing, power, audio, reproducible stages and boss/transformation transitions. Target 30 FPS sustained (33.33ms frame budget), not just a peak. Record median and p95 frame time and low-percentile FPS.
7. Old 3DS is a separate later compatibility project, not a constraint on this experiment.

Keep the existing diagnostics and launcher branches unchanged. Do not combine this experiment with their current media/progression runs.


## Physical New3DS test build (experimental)

Use a clean recursive checkout of `performance/psp-recomp-new3ds-native`.
The local builder produces a 3DSX linked with ahead-of-time ARM11 code generated
from the user's own plaintext MIPS ELF; it does not convert/repackage the ISO.
All data files remain in the read-only ISO on the SD card, and the boot ELF
hash must match. Do not distribute the generated executable or generated C++
with commercial code. The generic launcher with no AOT is a different build.

Windows with Docker Desktop (Linux container mode, Git installed):
```powershell
git clone --recursive --branch performance/psp-recomp-new3ds-native https://github.com/rodaich/Protector-of-Earth-3DS.git
cd Protector-of-Earth-3DS
powershell -ExecutionPolicy Bypass -File tools/build_new3ds_native.ps1 -Iso "C:\Games\game.iso" -Profile reference
powershell -ExecutionPolicy Bypass -File tools/build_new3ds_native.ps1 -Iso "C:\Games\game.iso" -Profile worker
```
Profiles: reference = AOT software scanout (best Azahar median); worker =
AOT PICA200 with core-2 worker; worker-cache = same with bounded ISO cache;
pica-control = PICA200 synchronous; software-cache = software with cache.
The worker requests core 2 only if New3DS is confirmed and reuses the existing
bounded startup timeout/fallback. Core IDs outside 0–3 are classified unknown,
not proof of affinity. The logs include raw and ideal processor values.
The output path is `build/psp-aot-local/<boot-sha256>/psp-aot-<profile>.3dsx`
and an adjacent JSON manifest. Install both profiles as separate homebrew
directories; copy only your ISO to `SD:/3ds/psp-iso/` (one ISO at a time).
Run through the Homebrew Launcher on the New 3DS. Do not copy the generated C++,
BOOT.BIN or ELF to the console. This experiment delivers 3DSX; CIA packaging
is separate and needs verified permissions and an installable title profile.

Before switching profile, copy `SD:/3ds/psp-iso/boot-report.txt` and
`media-report.txt` if available (the boot report resets at startup).
Use identical scene/controller route, wait for at least 120 guest vblanks,
record guest/presented FPS, ge_worker_active/actual/ideal, GPU vs software
frames and audio. Do not infer 30 FPS from Azahar. Audio decoding and VFPU
optimization remain unverified; no claim of complete compatibility.

Note: GitHub Actions builds from the user's supplied disc in temporary workspace
and stores only diagnostics/screenshots, not the game-derived 3DSX.
