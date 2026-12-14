# V39 — combined generic PSP native pipeline experiment

V39 extends V38 rather than replacing its fallback. All five priorities are
enabled together by the default Windows profile. There are no shipped PSP
assets or translated game executables.

1. **Offline native geometry:** the optional private V39 cold-run capture
   records exact PSP source bytes and the existing renderer's already-decoded
   untransformed PICA200 vertex layout (36/68 bytes), then the Windows/Python
   builder validates both checksums, BOOT SHA-256, sizes, and duplicate
   consistency, and produces a sorted native bank. The runtime loads at most
   2 MiB including metadata from the existing V36 cache budget, verifies
   exact raw bytes before copying, and falls back to the existing decoder on
   a miss. The bank is optional, not directly extracted from an ISO;
   capture and run the builder again to obtain it. Never distribute either
   the capture or native bank. No morphing or unsupported layouts are cached.
2. **Materials and GE translation:** 32 exact Citro3D texture environment
   templates are translated during initialization. Constant color is restored
   per draw. Fragment canonicalization removes only fields unused by the
   current translator (e.g. disabled blending, separate scissor state) but
   retains the complete model batch signature and all draw ordering.
   A 64-entry exact-byte index-range cache avoids rescanning repeat indexed
   primitives, bounded at 256 indices. No GPU commands are reordered.
3. **Hot AOT:** same V35 digest-matched sampled-PC ranking; the top four
   selected translation units get ARM instruction scheduling in addition to
   O3. FP remains strict, no AOT LTO, baseline flags for the remaining units.
   The manifest identifies actually selected units. No matching profile
   means no promoted units; not GCC PGO.
4. **Multicore:** core 0 retains guest execution and all Citro3D calls,
   existing audio worker on core 1 remains unchanged, optional core 2 worker
   performs SD reads from immutable loose resources into its own buffers.
   No guest pointer, GPU pointer or shared FILE* crosses threads. A full
   queue or unavailable core falls back to foreground file reads; application
   cannot select both the legacy GE worker and V39.
5. **SD read-ahead:** four 64-KiB cache slots plus one worker scratch block;
   one pending request, one in flight, sequential/large reads trigger
   speculative load; only complete verified byte ranges serve foreground
   requests. No foreground waits on the worker's file operations. Source
   identity and block offsets must match, including EOF. The reference flag
   v39-prefetch-reference.flag disables the worker. Geometry reference flag
   v39-geometry-reference.flag disables bank/capture.

Cold measurement uses V39 without captured banks. Warm CI uses one private
run to prepare both banks then repeats the same fixed guest-VBlank trace.
Reports only numbers, not asset bytes, and deletes the private caches.
Synthetic tests confirm exact variants, bounds, material operands, index
ranges and worker output; performance and rendering must still be validated.
