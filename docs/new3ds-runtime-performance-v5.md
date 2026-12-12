# V5 — shared geometry / GPU-first groundwork

The experimental V5 profiles retain the existing PICA200 sink and authoritative
PSP EDRAM software renderer. They share the same decoded vertices between the
two paths, eliminating the second vertex decode, lighting and skinning pass
when the native sink is enabled. The guest-memory snapshot used for both paths
is the one captured before rasterization. Draws with an alpha comparison that
cannot pass for any alpha value are rejected before the vertex decode and
software pixel loops, provided clear mode and stencil testing are disabled.
The reference profiles retain their original behavior.

The Windows GUI adds synchronous and worker variants with 8 MiB ISO cache and
AOT -O2; output names end in -v5. AOT and assets still come from the local ISO.

This is not an unrestricted GPU-only renderer. Software EDRAM is still needed
for CPU readback, render-to-texture, transfers, unsupported GPU draws and
scanout. The existing 3DS-resolution GPU surface cannot simply replace it.
There is no claim of 30 FPS before benchmarking on actual hardware.

## A/B test
Use the same ISO and same section of gameplay; test the V4 worker and synchronous
profiles, then the corresponding V5 profiles. Use START+SELECT and preserve each
boot report separately. Compare presented FPS, guest FPS, GE drain waits,
native/scanout frame counts and visuals. New report `ge-v5-summary` includes
shared draw and vertex counts, rejected draw count, shadow wall time and native
preparation wall time (microseconds). The times are cumulative within the GE
thread, not GPU execution times; do not add them to overlapping main-thread
times. The test enumerates every 8-bit alpha mask/reference and comparison
function, including all possible fragment alpha values for rejected cases.
