# Source-bound native script blocks (experimental V1197)
Owner-local generation from V1192 verified source word sequence plans and
V1194 exact archive/offset mapping; no original generated code or resource
is distributed. Each selected original handler is reproduced only through
the local converter with explicit original stack store, live dispatch
target, per-step actual word and PC guards, and original transfer-budget
accounting. The secondary opcode 66 subtype 7 is tied to the authenticated
original table and original closed handler; the packed stack read is
forwarded only when the original ordinary-RAM store succeeded. Fallback
resumes original logic at the precise current state.

V1196 authenticates actual original compressed/decompressed FileInfo
streams before binding source-offset maps. No execution enabled until
V1190 actual decoder-to-live-PC correlation is established. Candidate
and baseline both enable binder for diagnostic parity; architecture
sampled pre/post context and selected stores, plus exact original replay
hashes/audio/HUD, must pass before measuring clean timings. No physical
FPS claim, release change, or automatic native path enablement.

## Actual original replay outcome
The ARM11 build and both original B/A 14,400-VBlank fidelity replays
passed. Six actual original source archives were authenticated, and the
native route executed 69,397 block entries and 177,314 original script
instructions. All sampled pre/post context digests, 1,796,008 selected
store observations and ten top/ten bottom frame hashes, original PCM,
GE/cache/APZ/HUD were exact; zero guard mismatches or budget exits.
The isolated heavy-interval timing was 25.9752 → 25.4783 host FPS and
26.2582 → 25.9710 guest-clock FPS. This regressed against the previous
stable reference, so it is not a release. V1206 dense lookup and V1207
fast-only are intended to test overhead removal separately.
