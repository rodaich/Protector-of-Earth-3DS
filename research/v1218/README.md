# Shared suffix plus original terminal handoff (V1218)
From actual V1217 owner-local plan, validate exact original source words
and record bounds, keep all operand words live, and emit compact dense
source metadata. Actual private mapped plan: 248 blocks, 792 native
instruction occurrences, 235 terminal handoffs, 487 shared native
suffix nodes, 2,931 source offsets in 150 original FileInfo maps.
Terminal nodes lower exact original decoder operands and then jump
into the unchanged actual original handler; no simulated external
calls or unknown branches. Actual source immutable-binding guard,
word/PC/live target/transfer checks and original audit remain.
Actual dense lookup host test and devkitARM syntax passed. Actual
load-event host simulation: 7 binds, 241 hit PCs, 142,442 observed
entry visits, 24 peak pages, no pool refusal, exactly matching old
hashed registry. Actual native runtime/replay/FPS still pending.
