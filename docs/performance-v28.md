# V28 recovery and early native preflight
V27 profiles both got stuck after save selection: 226 ISO reads, no further
geometry or presentations despite tens of thousands of guest VBlanks.
V26 successful run continued to 310 reads and the first playable scene.
This is not evidence for a specific guest wait bug. V28 restores the V26
decoded texture cache and fixed native retry defaults. V27 fragment and
adaptive retry optimizations are independent experimental flags
(v28-fast-fragments.flag / v28-adaptive.flag). No guest data is patched.
V28 checks the already-observed render target before expensive native texture
decoding/state preparation. Authoritative software GE still executes first.
An incompatible second target drops the entire optional native interval by
the same fallback used before; same target and first target behave unchanged.
v28-reference.flag disables early preflight. v28-stall-diagnostics.flag
records bounded PC/RA, display address, guest progress, disk reads and draws
after 300 unchanged VBlanks, then every 600. It never advances guest state.
QA tests V26 and V28 with the same guest-VBlank-keyed input trace captured
from a successful V26 original ISO run, plus experimental flags and live
input. All use verified identical ISO and independent disposable SD,
with no generated AOT in Azahar QA. HUD detector is only a candidate,
visual validation required. No hardware speed claim.
