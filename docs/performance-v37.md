# V37 — production AOT emission, no transfer diagnostic calls

V36 remains the independent rendering experiment. V37 adds exactly one
code-generation optimization: `--no-transfer-records` from the pinned
PSPRecomp fork. The recompiler already supports the option in
`recomp/PSPRecomp/tools/codegen_main.cpp`. The runtime normally sets
`frontier_diagnostics=false`; without it `record_transfer` has no effect
except its branch/check overhead. The generator now omits those calls
entirely, rather than relying on the optimizer to remove unavailable-at-
compile-time diagnostics. No branch, delay slot, import, register, memory
or scheduler semantics are changed.

The upstream P3P3DS project reported about 17% less host dispatch time and
9.6% less host text size in its own experiment, not this workload or ARM11:
https://github.com/endercodezz/P3P3DS/blob/master/docs/3DS_PLATFORM.md
(section 8.2). This is a reason to test, not a performance prediction.

The Windows builder selects V37 by default; its separately labeled
transfer-debug control retains the original emitted transfer calls.
The same recompiler, flags, AOT profile, resource conversion and V36
renderer are used. Audit output is numeric only: source-byte count,
unit count and number of retained calls; production rejects any remaining
emitted record calls. Diagnostic tracing is not claimed to be available
in a production executable. The host compiler and Azahar jobs use
the same cold/warm replay and stop condition as V36.

Future experiments: selectively enable ARM11 instruction scheduling
in the hottest AOT units; measure emitted function size and code cache
pressure first; use per-subsystem wall-time for deciding CPU/GPU parallelism.
