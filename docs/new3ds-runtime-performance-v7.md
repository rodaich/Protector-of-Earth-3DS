# V7 — ARM11 conservative raster optimization

Experimental V7 builds add two optimizations to the V6 hybrid renderer:

1. Triangle scanline candidate bounds. Construct expanded half-planes in
   double precision for finite, bounded triangles, then intersect each
   scanline with these conservative bounds. Keep the exact same V4 float
   barycentric tests, interpolation, depth tests and 2x2 tile origins for all
   remaining candidate fragments. Degenerate, unusual, very small or
   off-range geometry uses the previous bounding-box traversal. This avoids
   many empty candidate tests without reducing resolution or dropping draws.
2. Non-textured opaque sprites: when color location is validated and depth,
   alpha, blend, stencil, clear and RGB mask are all disabled, fill scanlines
   with the packed constant color while preserving existing alpha/stencil
   bits for all four pixel formats. Other sprites use the original path.

The software EDRAM remains authoritative; no unsafe GPU-only mode or asset
conversion has been added. No per-pixel instrumentation was introduced.
The summary after the GE worker has drained contains
`ge-v7-raster-summary`: eligible triangles, original bounding-box
candidates, skipped candidates, and opaque span pixels.

The deterministic synthetic coverage test (3 triangles) removes 82.04% of
bounding-box candidates; the randomized test checks over 150 million
candidate pixels without losing any accepted pixels. This tests only
coverage in host C++, not physical console pixel throughput or FPS.
The opaque span test checks bytes against the old packed store for each
framebuffer format, including unaligned storage.

Compare V6 and V7 with the same ISO, trace, worker flag, save state/section,
and same hardware. Report FPS from a steady gameplay interval, ge-worker
drain waits, ge-v5 timings, and ge-v7-raster-summary. No FPS gain is claimed
until verified on the console. The prior profiles remain selectable.
