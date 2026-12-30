# Sparse resident pages, dense original block ID lookup (V1206)
Replace a per-decode open-address hash lookup with a bounded sparse page
index and direct 16-bit native block ID per word. Only pages with actual
compiled block entry points are resident, 64-page capacity (128 KiB of
IDs); other pages or exhausted pool fall through to original execution.
Archive identity and overlapping invalidation are still authenticated
by the loader; exact live instruction/PC/dispatch guards remain required.

Host tests: synthetic overlap/reuse/alias/pool-cap behavior; all 149
owner-local original map descriptors and 2,182 exact entry offsets
agree with V1195; replaying actual decoder load/unbind/bind events yielded
6 authenticated mapped loads, 24 peak pages, no pool refusal, 128 actual
trace entry PCs and 69,397 visit upper bound, exactly matching actual
V1197 measured native block entries. This is host lookup evidence, not
actual dense runtime or FPS evidence. V1202 uses this registry for the
next larger native CFG experiment.
