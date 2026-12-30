# V1180 — Offline StratWad code-range provenance (diagnostic)

The existing AOT compiles original Allegrex code, but the engine still executes
its own packed four-byte strategy-language instructions. Prior V869 observed
1,517,087 VM words, 6,091 stable guest program PCs, and exact original source
matches for 772,662 visits (50.93%) in R4S FileInfo. That audit matched whole
metadata blocks, not a parsed script index.

This pass locates the original relocation tags for StratWad roots in R4S
(0x8000010E) and map roots in R4M (0x8000010C), bounds-checks root fields,
and indexes two ranges indicated by their original relocation-bearing
pointers. The ranges are candidates only; they may contain data, constants,
and instructions. It reads only the owner-supplied FileInfo and relocation
blocks, not the audio or memory streams.

A separate compile-only diagnostic hooks the already generated original
packed word at its original decode label and the actual table dispatch
after the original load. It observes one bounded combat interval, writes a
private PC/word census, and never changes any guest instruction, register,
memory write or jump target. Compare the whole original replay (top/bottom
frame hashes, audio digest, GE, cache, HUD) before using the result. The
private matcher requires four stable consecutive original packed words,
checks exact aligned source bytes and classifies matched visits by
StratWad pointer range. Public summaries contain counts, not original
words or source asset content.

Command sequence is in the local queue. The intended next milestone is
an offline verified script index keyed by source ranges and original
program-address identity, then guarded native lowering for closed script
regions. A positive provenance match alone is not an immutability proof,
nor a speedup. Do not feed candidate words into a new compiler without
validating real code boundaries and original control/data semantics.

## Verified original evidence

The full owner-local inventory identified 177 valid primary R4S ranges,
including 51 archives with an explicitly null secondary end; no secondary
extent was invented for those. The primary ranges contain 4,627,452
candidate words, and 133 R4M archives contain a valid relocated map-root
pointer. The actual ARM11 diagnostic replay completed 14,400 VBlanks
with all ten original top and ten original lower screen hashes, original
PCM digest, GE, cache, APZ and HUD reports matching the stable reference.
The observed VM interval had 1,517,087 dispatches, no refused/unpaired or
missing dispatches, and 6,091 stable guest program points. All 994 qualified
source windows matched inside the primary ranges, covering 772,662 visits.
The private raw trace and source offset matches remain on the owner's
workspace and are intentionally not included here. The closed-handler
planner identified 195 source-backed runs (140,427 observed word visits
and 82,406 potential sequential edges). This is an offline compiler
research milestone, not a measured FPS improvement or a release.
