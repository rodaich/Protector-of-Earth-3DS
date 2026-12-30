# Word-free owner-private native script recipes (V1219)
The recipe stores only validated archive/record hashes, instruction
positions, widths and expected sequence hashes, plus hotness metadata.
No original packed instruction or operand words are embedded. At build
time, read the user's actual original FileInfo/relocation blocks,
verify records and bounds, extract original instruction words and
validate sequence hashes before emitting a private native plan.
Actual local round trips reconstructed V1200 256 blocks/714 instructions,
4,188 bindings/455 records/150 archives and V1217 256 blocks/830
instruction occurrences,2,964 bindings/370 records/150 archives,
exactly matching the actual original diagnostic-derived private plans.
The recipes themselves remain owner-private. Generic code can be shipped
with the builder without copyrighted asset content.
