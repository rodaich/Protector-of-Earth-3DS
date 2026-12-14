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

## V41.2 optional reduced internal target

Physical New 3DS report supplied by the tester: elapsed 275.079 s, 3067 presented frames (11.15/s session average), end estimate 14.26 FPS; 319935 model draws, 1.768 GB of texture byte comparisons, 186360 medium-cache too-large bypasses, 0 native prepared geometry entries. No AOT interpreter entries or texture failures. The timed AOT profile was disabled in that run.

Create an empty `sdmc:/3ds/psp-iso/v42-half-resolution.flag` to use 256x256 PICA200 color/depth targets in the logical 512x512 address/coordinate domain (visible PSP render area 240x136 instead of 480x272). Citro3D derives the viewport from target texture dimensions. Scissor bounds scale with outward rounding; logical projection, target address ranges, UVs, CPU framebuffer uploads (including movies), and LCD top-screen output stay unchanged. This reduces color/depth target storage and rendered pixel area by 75%, not total frame time by 75%. Texture and geometry correctness under lower raster precision is an experimental quality trade-off. Removing the flag restores the default targets after restarting.

The CI adds a half-resolution run and verifies the actual target dimensions in the boot report. Existing modes remain unchanged. This is not a claim of measured improvement on hardware. Profile and bank generation on the physical console are still valuable: use `hot-pc-time-profile.flag` and `v39-capture.flag` for a separate diagnostic run, quit normally, copy the resulting files beside the local ISO, rebuild and install the generated native geometry bank if present. Remove diagnostic flags for performance comparison.
