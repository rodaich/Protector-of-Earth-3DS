# V36 — exact identity memo and faster PICA200 scanout

## Measurement-driven baseline

The matched V35 warm Azahar run (49274793081, commit
e35396787cdaddd51dad46acdd2a29d33f253456) reached 4800 guest VBlanks,
2522 presentations (1987 direct GPU + 535 CPU), 237112 model draws and zero
skipped primitives/texture failures. In the battle-candidate interval,
1260 presentations / 135.295 s = 9.313 presentations/s (V34 9.119).
Resident geometry: 77662 hits, 152 misses, 9991800 bytes reused. Texture hash
ticks: 3160602056; prep ticks: 7530980928, vertex ticks: 1781958608.
These counters are not wall-clock profiling of the whole runtime and may
overlap. No measured New3DS hardware FPS follows from this replay.

## Changes

* **Bounded exact identity snapshots** compare the complete original hash
  span plus loaded CLUT words, with the unchanged descriptor. An unchanged
  texture bypasses the repeated 64-bit hash. The native texture-bank identity
  and decoder are unchanged. Every snapshot mismatch, missing/unaligned
  texture span, compressed format, capacity miss, or allocation failure
  retains the original hash path. In particular, do not assume immutable
  guest addresses or rely on undocumented memory-write hooks. Texture
  cache semantics within a GPU submission remain identical to V35.
* **Last descriptor cache** returns the last GPU texture if the complete key
  and checked submission match. Every GPU texture eviction clears the cached
  pointer; map rehash does not invalidate references. It does not bypass
  render-target sequence checks.
* **Unlit shader batches** skip rebuilding unused light-register keys,
  preserving the last enabled lighting setup and the shader enable bit.
* **CPU scanout** precomputes PICA Morton offsets and uses a packed
  byte reversal for valid RGB32 framebuffers. Existing 16-bit unpacking and
  forced alpha are preserved. Invalid source buffers fill black.
* Snapshot budget is computed after loading the native bank: maximum 4 MiB,
  retain 8 MiB ordinary heap headroom, no extra linear GPU allocation.
  Optional local `v36-hash-reference.flag` disables only the snapshot
  optimization for A/B diagnostics. V35 is available as a separate profile.
* Runtime summary separately exposes identity hits, hash calls, compared
  source spans, resident bytes, evictions, front hits and unlit batches.

## Testing
Host tests check exact hash results under data/descriptor/palette changes,
capacity pressure, null source fallback, span equivalence, and all visible
and untouched scanout pixels versus the original function. The synthetic
benchmark uses 24 unchanged 32 KiB textures over 180 iterations; its host
timing is not a 3DS performance claim. CI retains the same guest-VBlank
window and cold/warm comparison as V35, compiles a generic ARM11 runtime
and Windows builder, and collects phase reports and screenshots.

## Research-based follow-ups, not yet implemented

- DuskLight's separation of prepared geometry/materials from PICA submission
  (https://github.com/EstebanPdN/dusklight-3ds): extend offline preparation of
  generic verified immutable geometry, then replace hot renderer translation
  with prepared material/mesh handles. Do not embed game assets; local conversion.
- PPSSPP's documented texture cache and hardware transform
  (https://www.ppsspp.org/docs/psp-hardware/gpu/texture-cache/ and
  https://www.ppsspp.org/docs/settings/graphics/): use exact provenance,
  independently measure hashing, CPU state and shader work; preserve dynamic
  textures and transfer semantics.
- Citro3D queue semantics
  (https://github.com/devkitPro/citro3d/blob/master/source/renderqueue.c):
  future double-buffered submissions or worker pipelines need explicit
  fences and exclusive GPU ownership. Measure actual wait first.
- Recompiler: collect per-subsystem wall-time (not just function counts),
  compare register-local allocation, memory fast paths and selective O3
  on repeatable synthetic workloads. Avoid blanket fast-math or extra
  write instrumentation on every guest store.
- Reduce geometry translation further by identifying frequently repeated
  state subsets with controlled A/B tests. A parallel preparation worker
  should receive immutable inputs, never live guest pointers across a yield.
