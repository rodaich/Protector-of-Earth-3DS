# V41 – exact GE work reduction and timed AOT profiling

V40 Azahar results: V39 reference 9.383 FPS, V40 cold 9.313, V40 without epochs 9.365, V40 warm 9.282 FPS. The V40 epoch experiment had no hits. These are emulator measurements, not measured New 3DS performance.

V41 keeps the existing AOT, native GPU, geometry/texture caches and asynchronous read-ahead. It defaults to **epochs disabled**; epoch tracking remains an explicit comparison variant. Six read-only GE geometry/texture mappings now use the const pointer overload, avoiding false writable-pointer exposure. This does not prove that every decoded texture is permanently immutable: exact content validation remains authoritative.

- Direct GE register updates avoid the full command dispatcher only for opcodes whose original behavior is register storage, preserving the state-version and PC rules.
- Contiguous mapped little-endian CLUT ranges use a bulk copy; partial mappings fall back to original behavior.
- Exact word-block byte comparison on ARM retains byte-exact validity, with no probabilistic identity shortcut.
- Optional `hot-pc-time-profile.flag` enables sampled inclusive elapsed-time profiling (one out of 256 dispatches) and aggregate outer GE pump timing. Hash collisions in the fixed profiling table are counted. This is sampled inclusive time, not exclusive instruction cost. Copy `hot-pc-time-profile.txt` beside the ISO for the next compilation; absent or incompatible profiles fall back to existing call-count data.
- Duplicate-index triangle counting is enabled for evaluation. The optional `--v41-drop-degenerate` variant omits only triangles with repeated indices. Distance-based LOD and visual quality reductions are not enabled by default.
- The CI compares cold, warm, epoch-enabled and degenerate-reduction variants. Diagnostic runs include timing instrumentation and are not strictly identical to V40 measurements.

No V41 FPS result is claimed until the Azahar workflow produces a report. Physical hardware measurements are a separate requirement.

## V41 build fix
The initial CMake configuration failed at a brittle multiline GE command-dispatch patch anchor: the earlier list-offset compatibility patch inserts a state update between the two anchor lines. Use the existing V40 GE command counter as the single-line insertion point and keep the original dispatcher intact, including the per-list offset update on the fast path. An actual CMake patch-chain regression test now complements the literal test, including repeated application.
