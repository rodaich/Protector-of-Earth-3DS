# V1190 — load-time binding of original script records

V1188 established structurally bounded original StratWad records. V1190
reuses the earlier verified original HVS streaming decoder entry/exit
(0x08882ED4 / 0x08883040), now in the same internal V1189 diagnostic replay
that captures real script-entry PCs and successor widths. No decoder
commands are changed. It reads only existing ordinary guest RAM spans
at the original decoder exit, computes exact compressed-input and
decompressed-output chunk SHA-256, and records the actual destination
address and guest frame. The host streaming SHA test compares nine input
lengths across five chunk sizes with the previously verified SHA function.

The owner-local matcher reconstructs complete ORIGINAL R4S FileInfo
streams using the exact original input/output hashes and destination
continuation. It correlates completed decoder output bases with the strong
live original source PC/source-offset matches and actual record entry PCs.
The source files, music, code words and private destination addresses are
not part of this source project or public report.

A successful complete-stream base match could support future builder-
generated script IR/native dispatch keyed by the original loaded record
range, instead of per-word global content searching. It remains necessary
to prove the original relocation/allocation lifetime and guard live
instruction bytes; no assumption of immutability. This is a structural
diagnostic, not an FPS improvement.

Actual original replay matched 158 compressed/decompressed FileInfo chunks,
11 complete original streams and five independent live source-base
correlations (4,007 actual guest PCs, 1,047,571 instruction visits).
The complete binding correlates 31 actual original entry PCs. This
validates the provenance prerequisite, not the execution of native
script blocks or an FPS increase.
