# V40 — CPU and exact GE hot paths

V39's matched Azahar route rendered approximately 9.38 presented frames/s; it
still compared ~1.20 GB of texture snapshot spans in the warm run. This is not
a hardware benchmark. V40 keeps V39 native assets local, all rendering state,
scheduler and frame pacing rules, and adds:

* RAM-page epochs: each translated/ordinary store, bulk zero/copy, and LZ copy
  marks the affected 4 KiB pages. A monotonic stamp is assigned on validation.
  The maximum stamp is an exact proof only for the same address/range with no
  mutable raw pointer exposure. Mutable mappings permanently revoke the proof;
  VRAM, invalid ranges, overflow, or modified pages use the original exact
  bytewise comparison. CLUT bytes still require exact comparison. One of every
  64 successful proofs is audited byte-for-byte; any detected mismatch disables
  the optimization and is a CI failure. This does not add a new source hash.
* Exact descriptor front cache: retain V36 single most recent descriptor and
  add 32 direct-mapped slots, full nine-word key comparison, checked-frame
  guard, and invalidation on **all** texture map erasures.
* Exact GE signatures: compare pending batch state bitwise in sections before
  constructing another signature. Same registers, matrices, optional bones,
  lighting, pointers, index capacity and batch ordering as V39. No merging of
  draws with different observable state. Direct RAM GE fetch removes duplicate
  bounds checks while VRAM/invalid command fetch behavior is preserved.
* Exact positive PC dispatch cache on the outer non-diagnostic dispatcher:
  256 entries; retain exact PC lookup on misses, interpreter fallback, import
  replacement and register invalidation, scheduler and observer hooks.
  The eight hottest profiled AOT units may use instruction scheduling, vs four
  in V39; all FP and transfer-record semantics are unchanged.
* CPU epoch telemetry: bytes actually compared, bytes avoided, audit failures,
  extra front hits, signature joins/builds, and exact dispatcher hits/misses.
  GPU counters and matched VBlank replay remain in the report.

The RAM owner remains single-threaded; the V39 background reader only reads
immutable host buffers. Build rejects V40 with asynchronous GE. The original
comparison path is always available: choose V40 A/B control in the GUI (or
`--revision 40 --v40-no-epochs`) to compile away write marking but retain the
other V40 optimizations. This is essential because tracking every guest store
may cost more than the comparisons saved. Choose V39 for full baseline.

## Validation

Run `python3 tests/run_v40_memory_test.py` and
`python3 tests/test_gpu_v40_patch.py`. The former exercises the patched actual
GuestMemory source across all store APIs, bulk writes, aliases, cross-page
stores, read-only/mutable mappings, 10,000 randomized stores and exact
signature/texture/PC cache invariants. The latter verifies the pinned GPU
patch anchors. CI also runs earlier regression suites and compiles ARM11, then
runs cold, warm, and no-epoch cold profiles through the same private local ISO
replay. No proprietary title data or generated AOT executable is uploaded.
The Windows builder independently compiles local supplied input without Docker.
