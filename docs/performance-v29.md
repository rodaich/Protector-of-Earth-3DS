# V29 — exact texel reuse and AOT validation

V28 compatibility basis: all four reference tests reached initial 3D scene.
V29 adds a collision-free lazy decoded cache for textures with at most 16,384
texels within the existing exact source/palette snapshot bound. Two entries
add at most 132 KiB of storage; allocation failure or larger textures retains
the V26 path. Guest EDRAM remains authoritative. White-modulate and replace
texture combine shortcuts retain exact per-channel results.
Adaptive native retry is enabled synchronously by default; the V29 reference
flag disables both adaptive retry and dense cache, retaining V28 admission.
The bounded target-pair histogram reports actual raw draw/display addresses,
stride and format. No per-draw I/O. Native geometry is never accepted merely
because a target looks like another back buffer. Do not skip guest raster
writes before implementing reliable guest read/write/transfer coherence.

The V29 workflow compares two interpreter runs with identical replay inputs
and performs a separate local AOT build from the owner ISO on the runner.
The AOT job tests the generated resource pack without ISO and uploads only
diagnostics and actual test captures (not generated code, archive or 3DSX).
Linux CI uses a devkitARM container; the Windows builder still uses native
MSYS2/devkitPro without Docker or WSL. All emulator rates are distinct from
hardware rates; the HUD is only a candidate requiring visual confirmation.
