# Original dynamic native-call target census (V1204)
Combine target/return capture with the existing V1198 diagnostic replay,
rather than requiring a second emulator session. Original call operand
is read by the original handler, then its live target is observed;
the original call, return and dispatch are unchanged. Compare actual
B/A target counts and returns exactly, correlate independently verified
original source operands to actual loaded targets and registered AOT
entry addresses. Diagnostic only; no performance claim or direct
external call replacement.

Actual B/A original target/return census matched exactly: 129,453 calls
and returns, 424 stable original call PCs, 77 registered native target
addresses. All 124 source-bound raw operands resolve uniquely to a
registered target in the observed route. The hottest original target
was called 52,321 times. These are original target identities observed
at runtime, not a reconstructed or assumed relocation table. Native
direct-call replacement and physical performance remain unvalidated.
