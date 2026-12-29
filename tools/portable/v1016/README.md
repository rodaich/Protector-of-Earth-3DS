# V1016 complete nonzero original .text coverage (host proof)
The previous automatic global CFG emitted 200,163 unique instruction labels,
35,649 inlined delay-slot-only positions, 99.9784% of the original text words.
The uncovered 51 positions contained a fully supported conventional 47-word
stack-balanced function and a lone direct tail thunk with its NOP delay slot.
The conservative second-pass analyzer adds only closed isolated gaps with
proved stack/return-address saves and restores, supported local branches,
known direct calls/imports, and complete CFG+delay-slot proof; tiny isolated
tail thunks require a known target and zero alignment padding.
Actual owner-local ELF host analysis now yields 5755 entry seeds, 200205
unique labels, 35656 delay-only positions; 235861/235863 text words covered.
Two zero padding words remain unclassified, zero unsupported nonzero words.
Native code generation and ARM/gameplay validation still required. No FPS
claim: the added code was not invoked in the tested replay. The patch is
generic and does not contain original code or assets. Existing experimental
hardcoded source/entry-ID transforms must be re-certified after new seeds;
do not silently combine with the stable builder until original tests pass.

The supplemental linker is a safer alternative to renumbering all old entry
IDs: regenerate a complete owner-local reference, require every original
generated block to remain byte-identical after ID normalization, append only
new entries to the old dense tables, preserve old IDs/optimized bodies, and
register using the same original native unit pointer. Synthetic structural
test passed; actual full generated source and ARM validation pending.
