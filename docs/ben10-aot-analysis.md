# Ben 10 AOT code/data analysis

## Reference sample

- Input: audited `rodaich-patch-1:BOOT.BIN`
- SHA-256: `054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee`
- PSPRecomp load base: `0x08804000`
- Analysis source: pinned P3P3DS/PSPRecomp, with the build-time section-boundary overlay

## Code/data boundary correction

The upstream analysis originally treated every byte in an executable `PT_LOAD|PF_X`
segment as candidate instructions. PSP PRX files can place literal pools, strings,
jump tables and packed data in those segments. Linear scanning therefore created
large numbers of false function/block starts and unsupported traps.

The Builder now applies an idempotent, fail-closed overlay to
`PSPRecomp/src/program_analysis.cpp` before configuring CMake:

1. Read ELF sections marked `SHF_ALLOC | SHF_EXECINSTR`.
2. Intersect each section with mapped executable `PT_LOAD | PF_X` file-backed ranges.
3. Merge overlapping/adjacent executable ranges.
4. If section metadata is absent or yields no usable executable range, retain the
   prior executable-PT_LOAD fallback for stripped PRXs.

This is a working-tree patch to the pinned submodule; it does not rewrite or fork
the upstream Git submodule commit. CMake stops with an error if the expected
upstream function changes, rather than applying an uncertain textual patch.

## Measured reference audit

The first section-aware audit generated these results:

| Metric | Before | After |
|---|---:|---:|
| Raw unsupported traps emitted | 4,782 | 28 |
| Likely embedded-data traps | 4,024 | 0 |
| Actionable unsupported candidates | 758 | 28 |
| Actionable VFPU/COP2 candidates | 20 | 0 |

The remaining 28 words are all `0x000001CD` (`BREAK` with code field 7). The pinned decoder previously reported them as `special?`. The Builder now applies a fail-closed overlay that decodes SPECIAL function `0x0D` as `OpcodeKind::Break`, marks it as a terminal control-flow exception with no delay slot, and emits a precise AOT stop containing the guest PC, instruction word and BREAK code. It does **not** replace BREAK with NOP or continue past it. This is architecturally safe fail-stop handling, not full exception delivery: a PSP CP0/exception-vector model is still needed if the game executes one of these sites and expects a handler to resume.

The native reference build still compiles the generated AOT units and links a
3DSX/ELF/SMDH. These metrics are static analysis, not proof that all code paths
execute correctly or that the game reaches gameplay on hardware.

## Regression protection

The host test `psprecomp_code_section_test` creates a synthetic ELF where a
single executable PT_LOAD contains both `.text` and `.rodata`. It verifies
that section-aware analysis includes only the executable section, and that a
stripped ELF with no section metadata still uses the PT_LOAD fallback.

The reference AOT workflow also gates against:
- nonzero likely embedded-data trap count;
- nonzero actionable VFPU/COP2 candidates;
- more than 32 actionable unsupported candidates.

These thresholds apply only to the pinned, SHA-256-verified reference BOOT.BIN.
They are not assumed for every user-modified ISO.
