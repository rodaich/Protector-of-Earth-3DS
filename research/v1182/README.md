# V1182 — direct native operand forwarding in original hot VM handlers

V1180 proved the original 177 StratWad primary ranges and 772,662 actual
source-backed opcode visits. V1181's concrete unique word-pair selection
only covered 4,800 observed edges and was withheld before ARM compilation.
The next candidate instead targets the two actual highest-frequency original
VM opcodes, 66 and 130 (217,121 + 215,596 = 432,717 occupied decode events,
28.52% of the 1,517,087 observed original interval). This is not a statement
about the percentage of CPU time or FPS.

Unlike earlier V214 coalescing and V857 global one-shot capture, this pass
specializes only the two chosen original paths at the already fetched
packed word. It performs the original main-RAM stack store, preserves the
original decoder state and read of the live relocated dispatch table, and
checks the exact original target and real local transfer budget. Opcode 66
forwards the two just-written contiguous byte/halfword values and preserves
its original conditional branch. Opcode 130 forwards all three original
stack byte reads, but only after its one intervening guest data load is
proven ordinary RAM with no observer. Any slow mapping, changed target,
or budget boundary keeps the original handler. No original guest writes,
script actions, or external calls are skipped.

The source generator checks the exact original local boot ELF and generated
merged VM unit. Original generated bodies and actual resource data stay on
the owner's machine. Host tests compare 100,000 random original handler
states plus 100,000 decoder/transfer-budget cases. The A/B replay must
match the complete original top/bottom hashes, PCM, GE, cache/HUD and
sampled all-register context; every chosen handler prefix post-state is
also folded into an original/candidate digest to check precise semantics.
Clean pass disables audit to measure actual FPS separately. No hardware
proof from Azahar; no promotion if it fails both-clock comparison to the
known V839 stable reference.

## Measured outcome (original replay)

The ARM11 build passed the full original controlled replay with all ten
top/bottom original image hashes, PCM/GE/cache/APZ/HUD and all original
architectural digests equal in both audit modes. Actual direct dispatches:
217,121 opcode66 and 215,596 opcode130, eliminating 1,081,030 original stack
subreads; no slow stack/table/base, target mismatch, or budget fallback in
the observed interval. Isolated clean heavy interval on Azahar was
24.8328 -> 25.5308 host presentations/s (+2.81%), 26.2657 -> 26.3645
guest-clock presentations/s (+0.38%). The older proven V839 reference was
25.9354/26.3486; the result does NOT pass the two-clock speed gate and does
not replace the stable builder. Not a physical console FPS claim.
