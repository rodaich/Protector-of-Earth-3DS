# V6 — offline resource-access optimization

V6 retains V5 shared geometry, safe rejected-draw elimination, native audio
and the optional GE worker. It adds an address-only resource plan compiled
into the 3DSX. The original ISO is still required and no commercial data
is shipped or converted. The Windows builder scans its ISO9660 directory
metadata, selecting up to 16 32-KiB blocks likely to contain small assets.
The plan is advisory: cache bytes always come from the mounted ISO.

A cold large read remains one contiguous disk operation; complete planned
blocks are copied from the existing caller buffer into the bounded cache.
Later large reads may reuse resident planned blocks, while all other spans
remain contiguous direct reads. No new cache capacity or startup prefetch.
Allocation failure falls back to reading original data. Maximum cache cost
of 16 planned blocks is 512 KiB within the existing cache capacity, plus
a bounded trace table. Offline metadata heuristics may not identify actual
hot archives; measured traces take precedence.

## Two-pass refinement
1. Build the V6 worker or synchronous profile and test the same scene.
2. Exit with START+SELECT. Copy `/3ds/psp-iso/iso-read-trace.txt` to the PC
   directory of the original ISO. The trace records bounded approximate
   block access frequency, ISO size and boot SHA-256, not game bytes.
3. Rebuild the same V6 profile. The builder automatically learns the top
   repeated blocks if the trace matches. Test identical gameplay again.

Use `iso-plan-v6-summary` (seeded blocks, planned requests and cached bytes)
and `ge-v5-summary` to compare with V5. The synthetic test demonstrates
75% fewer SD bytes for repetition of an aligned four-block read with
three hot blocks; this is not a game FPS gain or a hardware measurement.

This does not yet convert textures, audio, or video offline. Their guest
semantics and runtime access paths need separate validation.
