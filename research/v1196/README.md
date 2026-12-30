# V1196 — authenticated load-stream binding component

Offline builder creates a private compressed FileInfo identity catalog for
the exact selected original source record maps: expected compressed prefix,
consumed length, input/output SHA, output extent and verified descriptor ID.
No original compressed bytes are included in this source repository.

The bounded binder observes the existing original streaming decoder
entry/return without replacing the decoder. It accumulates input and output
hashes through real ordinary-RAM spans across sequential destination chunks,
filters source candidates, requires BOTH exact complete input/output hashes
and descriptor identity, and registers the output range only on success.
Any original decoder write invalidates overlapping prior registrations.
Pending/stream/candidate shortages, malformed mappings and identity
mismatches leave the original interpreter path. Runtime native block code
still must guard actual live original instruction words and targets.

Synthetic two-chunk staging-buffer-reuse and corrupted-output tests pass.
The owner-local actual 11_01 R4S original FileInfo compressed/output fixture
also passes the two-chunk host simulation and finds every generated native
block offset in its correct verified descriptor. These are host component
tests, NOT a claim that the actual original PSP decompressor output base
equals its live script PC base. That is the separate V1190 actual replay.
