# V34 — exact GE state reuse and AOT entry sampling

V33 warm measured 2522 presentations in 262.04 seconds, 9.21 FPS in the
first playable area, 237112 model draws, 1264 vertex-arena flushes, zero fast
draws and zero GPU texture failures. The resident bank eliminated repeated
storage reads; it did not eliminate per-draw CPU work.

V34 retains original data, V33 resident textures and the same synchronous
PICA200 renderer. Identical writes to proven register-only GE state and
matrix cursor selection no longer invalidate an otherwise unchanged draw
state. Matrix data still advances its cursor each time and compares the
actual destination bit pattern; CLUT loads and transfers always invalidate.
The existing fast model draw path can then reuse the pending batch. No
draws are intentionally omitted. The fallback full state signature still
compares every original field; its construction uses one resize and
contiguous copies, and the descriptor hash uses 32-bit arithmetic with
full equality. Last VTYPE layout is memoized. With sufficient linear
space, the arena increases from 1 to 1.5 MiB, under the 16-bit index cap,
with 1 MiB fallback. Texture budget is still negotiated after allocations.

The existing opt-in hot-pc-profile.flag now samples AOT entry counts on
outer, indirect and direct chained paths every 512 entries. Counts are
frequency, not elapsed CPU cycles; interpreter sampling remains available.
The Windows builder can use a local matching hot-pc-profile.txt from the
console to select hot generated units; no precision changes or LTO on
large AOT units. The measured V34 run collects the profile but does not
claim to have recompiled against the new results.

Tests: exact pinned source anchors, signature/arena bounds, prior
resident bank fixtures, generic ARM11 compile, and matched 4800-VBlank
cold/warm replay with the same guest input trace, no ISO on the SD.
Measure actual presentations, model batch count/fast draws, arena
flushes and phase-specific FPS; do not infer hardware FPS or gameplay
compatibility beyond the tested scene. V33 remains in its own branch.
