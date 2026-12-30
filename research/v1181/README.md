# V1181 — owner-local guarded native packed-script pairs

A structural experiment distinct from earlier generic VM handler caching:
select two consecutive observed original packed instructions from V1180's
source-backed private runs, generate their original closed handler statements
with the exact packed operands at builder time, and execute two native
steps with direct control transfer. The candidate preserves original guest
stack-word store, register assignments, actual relocated dispatch-table read,
all source handler loads/stores, original local transfer budget, and exact
next-word fetch AFTER the first handler. If the next actual word differs,
the stack write cannot take the existing main-RAM fast path, the original
target changes, or the local budget expires, the original dispatcher
continues. No speculative fetch, frozen original script state, or hand-made
game behavior.

The generator authenticates the owner-provided original boot and original
generated unit. It emits no game content from this repository: the compiled
original source is generated locally. Candidate selection requires sufficient
real observed source-backed closed-run coverage. The counters/digests are
opt-in and compare baseline versus candidate original register context and
store address/value/width order over the same combat interval, in addition
to exact original top/bottom images, audio, GE, HUD, and replay progression.
Clean scoring is separate, with audit disabled; compare both host and guest
clocks and the actual old stable V839 baseline, not just the same new binary.
No performance/hardware claim until measured.

The host test checks 100,000 randomized original fast-decode register states
and original dispatch transfer-limit transitions. It is not proof that
the game compiles or runs; that requires the original replay described
above.
