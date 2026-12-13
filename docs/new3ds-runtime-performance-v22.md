# V22 — menu and world-rendering workload profile

Regression workload: user-owned ULUS10307 disc (read-only). V21's first 499.4 s averaged 3.36 guest VBlank callbacks/s under the Azahar generic interpreter, versus V20 3.38 over 500.8 s. V21 provided 4,672,512 PCM frames with zero dropped frames, but did not establish gameplay FPS. Physical-hardware reports show sustained scanout and substantial software raster work. No AOT or hardware performance gain is assumed from emulator results.

V22 retains the PSP-visible software EDRAM and GPU compatibility path. It does not change disc data, game instructions or timing. It adds:
- exact comparison against the last successfully presented software framebuffer (up to 557,056 bytes); an attempted native frame invalidates the snapshot, allocation failure gracefully disables it;
- early elimination of proven all-fragment alpha rejection, before vertex decode and software raster (no stencil, clear or depth write side effects);
- 256-entry per-draw exact texel memo only for verified contiguous swizzled/indexed source data, disjoint from both color and depth destination mappings. Disabled in GE-worker builds; no persistence across guest draws;
- cumulative per-interval raster pixels, raster time, native preparation time, texture cache hits/misses, and duplicate scanouts. Guest callbacks and actual new presentations remain separate metrics.

The new revision is selectable in the Windows builder. V22 synchronous is the default, while prior revisions remain available. Test the exact same disc and profile before claiming FPS. QA uses the generic runtime without generated guest code, preserving the original ISO. The hardware builder's existing local input supply path is unchanged.

Host regression tests cover exact byte equality (single-byte mutations, format/layout changes, invalidation), overlap guards, all cached samples and direct-map collisions. No synthetic benchmark is a measurement of game FPS.
