# V1189 — original entry-to-record and next-PC width proof

Earlier V875 observed 28,760 original entry marker calls, 74 entry PCs and
32 source-mapped entry PCs, but did not have validated script record lengths.
V1188 now brackets 7,263 structural original records using independent
relocated pointer boundaries. V1189 revisits the actual original entry
marker and records exact +4/+8/+12/other successor deltas within each
original native VM invocation (reset at the actual script-entry marker).
It preserves original instruction flow and emits a private owner-local
address/word table. It does not yet lower any script.

The analyzer requires the exact old original PC/word/visit census, resolves
actual original first-entry words into the source-matched record spans, and
compares observed successor widths with the conservative original handler
width inventory. A matching entry PC is evidence of entry into a bounded
record, not an assertion that a complete script control-flow graph or code
immutability has been proved. Full original image/audio/GE/HUD replay still
required. No performance claim from this diagnostic.

Actual 14,400-VBlank original Azahar fidelity replay passed. In the
controlled heavy window all 550,975 observed fixed-width transitions
matched the independently derived original handler width, with 21,175
two-word transitions. This is source/dispatch evidence, not a new FPS
measurement or hardware validation.
