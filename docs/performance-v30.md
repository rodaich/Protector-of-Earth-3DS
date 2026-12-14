# V30 — direct PICA200 candidate and offline directory
The V29 AOT run reported 0 actual GPU frames and 455 s of reference software
rasterization. Its most common draw/display disagreement was the two alternating
PSP buffers 04000000 and 04088000. V30 selects the existing, pinned
P3P3DS hardware backend (platform/3ds/gpu_renderer.cpp), not the old shadow
renderer: individual PSP color targets, model/skin transform shader, native
texture cache, state batching and GPU blit of the selected display buffer.
No duplicate software raster is invoked in this mode. GE is synchronous on the
main thread; DSP worker remains unchanged. Do not combine with experimental
GE worker. This is an experimental compatibility profile: upstream explicitly
does not synchronize all GPU pixels/depth back into guest EDRAM, and has
limitations for lines, points, fog, and partial GPU/CPU modifications. It can
display incorrectly or fail for titles relying on these features. Create
v30-reference.flag in sdmc:/3ds/psp-iso and restart to run the V29 hybrid
renderer instead. Do not infer physical hardware speed from emulator speed.

V30 builder extracts original files, hashes them for a local integrity manifest
and builds resources.index (case-insensitive virtual filesystem, original
enumeration order and exact extents) on Windows. Copy resources/ and
resources.index to SD:/3ds/psp-iso/, and the generated 3DSX to the usual homebrew
location. The ISO is not needed. The manifest stays on the PC.
The index eliminates directory scanning and ISO parsing on the handheld, not
the cost of reading game bytes. Unknown embedded/container formats remain
byte-identical; they are not claimed as converted. Native texture/PCM caches
need format-specific parsers and runtime lookup keyed to original content,
including ATRAC stream history and loop semantics. Replacing compressed
guest assets without these adapters would break guest offsets and HLE imports.
Do not distribute ISO-derived files or compiled game modules.

The QA workflow compiles ARM11, compares matched interpreter replays and
independently builds the AOT executable/loose files locally from the existing
test input. It uploads diagnostics only. An actual GPU-present count and HUD
candidate are required for the direct backend; the candidate still needs visual
inspection. Windows GUI remains native (no Docker/WSL on user machine).
