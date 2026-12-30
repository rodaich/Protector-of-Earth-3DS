# Full original direct threaded VM dispatch (experimental)
The authenticated original primary (256 entries, 224 unique targets)
and secondary (15 entries, 7 unique targets) tables map to original
generated labels. GNU ARM11 labels-as-values avoid the original
PC-to-entry table plus switch when the live target is exactly the
authenticated original target. The original live table read and transfer
budget are preserved; mismatches resume original dispatch. No original
table data or generated source is distributed. B/A samples original
ordered primary/secondary targets and architectural context, checks exact
original 14,400-VBlank replay/PCM/graphics/HUD; O/P timing separately.
Actual ARM11 syntax check passed. A syntax check is not a gameplay or
performance result; no release or physical FPS claim.

V1204 adds a bounded original opcode129 target/return census to these
same two diagnostic runs, so the next native-call experiment can be
selected using actual loaded target identities, not raw operand guesses.
The combined generated unit passed devkitARM syntax-only checking.

Actual original B/A 14,400-VBlank replay completed with all ten top and
ten bottom frame hashes, original PCM, GE/cache/APZ/HUD matching.
The native route performed all 1,517,087 primary and 217,121 secondary
dispatches directly, with zero mismatches and identical 54,195 sampled
architectural states. Isolated heavy timing was 25.3206 → 26.1438 host
FPS and 26.3496 → 26.3825 guest-clock FPS. This is not a robust gain
against the stable baseline and is not a release.
