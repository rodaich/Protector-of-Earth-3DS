# V38 — medium GPU-resident vertex blocks

V35 warm reused 77,662 small blocks, but 159,298 model runs still used the
transient path. V35 admits at most eight vertices in its resident cache.
V38 tests a second tier of 9–32 unskinned or 9–16 skinned vertices, using
only 82.5 KiB of the previously unused tail of V35's GPU vertex arena.
The original small tier and transient region are unchanged.

The medium tier has 64 model slots (4-way) and 8 skinned slots (2-way).
It uses exact guest bytes, VTYPE, address, count, material, byte length and
stride. A slot read by a pending GPU submission is immutable until the
existing fence completes. A miss, collision, unsupported layout, missing
source or oversized block uses the original path; no primitive is dropped.
Morph targets still use the original decoder. Separate dirty spans are
flushed at submission; the 16-bit index cap and linear memory allocation
are unchanged. The optional ordinary-heap metadata allocation uses
nothrow and is about 150 KiB.

The host test includes repeated draws, changed bytes, four-way collision,
fence release, mixed skin/model slots, 100,000 randomized requests, and
guards every byte of V35's arena region. The synthetic randomized stress
deliberately exceeds cache capacity: the high blocked count is safe fallback
evidence, not a predicted hit rate. The separate runtime report exposes
candidates, hits, bytes reused, blocks too large, raw-missing and blocked
slots so the allocation can be tuned from real workloads.

V38 inherits V37 production AOT and V36 texture/scanout improvements.
Its own matched Azahar CI run must show whether the additional tier
improves presentation frequency. No hardware-FPS guarantee.
