# PSP GE to PICA200 renderer: staged implementation

## Implemented and tested

- Bounded linear command-word audit in `poe_ge`.
- Bounded display-list executor in `poe_ge_exec` with caller-provided PSP address translation and memory reads.
- Dedicated GE address-state module for BASE (4-bit high address nibble), OFFSETADDR (24-bit value shifted by 8) and ORIGIN (current command address); overflow-safe 32-bit resolution.
- CALL/RET stack with the PSP two-slot limit, including preservation/restoration of OFFSET across subroutine calls (BASE is not restored), unconditional JUMP with low two target bits ignored, END termination, command budget and call-depth budget. A third nested CALL is ignored, matching the PSP GE behavior.
- BBOX callback contract plus conditional BJUMP: branch only when a supplied bounding-box test reports the box outside; unknown results fail safely instead of guessing.
- SIGNAL and FINISH markers are retained and dispatched to the host callback when the matching END is reached. Signal behavior modes and asynchronous interrupt scheduling are not yet emulated.
- Invalid/misaligned target, memory fault, stack underflow/overflow and command-limit reporting.
- BJUMP is explicitly rejected until SIGNAL/condition semantics are implemented.
- VTYPE layout calculation and bounded decoding for UV, color (5650/5551/4444/8888), normals and positions, including signed 8/16-bit and float components.
- 8-bit and 16-bit indexed streams plus non-indexed sequential indices. PSP unsigned bone weights are decoded using the documented scales (u8 / 128, u16 / 32768); the CPU triangle path applies up to eight 4x3 bone matrices to positions and normals before the world/view/projection transform. Host tests cover two-bone blending. This is floating-point host emulation, not yet bit-exact GE float24 arithmetic.
- GE register state now tracks resolved VADDR/IADDR, VTYPE layout validity, PRIM type/count and all six viewport scale/center registers decoded from PSP 24-bit floats. The display-list executor can update this state automatically as commands execute. The command auditor's PRIM bitfields were corrected to count in bits 0–15 and type in bits 16–18.
- Added conversion of PSP GE 24-bit command floats into IEEE-754 single precision for matrix/register decoding.
- GE matrix state (`poe_ge_matrix`): WORLD/VIEW/TGEN 4x3 matrices, PROJ 4x4, and eight 4x3 bone matrices are decoded from GE NUMBER/DATA commands. Values are stored column-major as `PoeGumMatrix`; `poe_ge_matrix_mvp()` composes projection × view × world. Per-matrix dirty flags and overflow counters are exposed. Host tests cover transforms, indexing, projection composition inputs, bones and overflow. Hardware behavior for matrix-index overflow remains unverified.
- CPU geometry pipeline connects GE state, indexed/non-indexed vertex reads, attribute decoding, MVP/viewport transformation and triangle emission.
- Homogeneous Sutherland–Hodgman clipping against all six canonical clip planes; generated vertices interpolate UV/color/normal/weights and are viewport-transformed before triangle fan emission.
- Vertex stride and each attribute offset are calculated with overflow checks; indexed vertex reads are bounds-checked.
- Triangle list, strip and fan assembly, with strip winding alternation and complete index validation before callbacks.
- MVP transform to clip/NDC coordinates, homogeneous divide, clip-code generation and explicit viewport mapping; non-finite values and near-zero W are rejected.

The executor now applies BASE, OFFSETADDR and ORIGIN internally when an address-state object is supplied; CALL/RET save and restore the offset register. A custom resolver remains available for integration with a PSP memory map. This avoids treating the low 24-bit command payload as a complete host pointer. The memory reader remains injected by the PSP runtime.

## Not yet a renderer

Primitive assembly, MVP/viewport transformation, and CPU-side homogeneous clipping are implemented as modular stages. Matrix and viewport commands are now decoded into `PoeGeState`, but the executor can now optionally invoke the CPU triangle pipeline on triangle PRIM commands when the runtime supplies a PSP memory reader and triangle callback. This is not yet a Citro3D submission backend. Texture decoding, PICA200 state mapping, Citro3D submission, and image-equivalence tests remain unimplemented. The integer attribute values are exposed in source numeric units; per-game fixed-point scaling still needs confirmation. The module executes bounded display-list control flow only. No claim of game rendering or visual equivalence is made.

## Next milestones

1. Connect the integrated address and BBOX callback contracts to the runtime vertex/memory state; implement SIGNAL behavior modes and asynchronous interrupt scheduling.
2. Decode VTYPE/index streams completely, including weight attributes and packed formats.
3. Matrix/viewport decoding is host-tested. Remaining: implement scissor/depth state, through-mode and texgen, then map emitted triangles into Citro3D.
4. Implement polygon clipping and sprite/line/point primitive conversion.
5. Map texture formats/swizzle, palette, wrap/filter, lighting and texture combiners.
6. Map blending and alpha/depth/stencil tests, then submit batches through Citro3D.
7. Compare deterministic captures against a trusted PSP reference.

Reference for PSP vertex formats, unsigned weight scaling and skinning order: PPSSPP GE vertex pipeline documentation (https://www.ppsspp.org/docs/psp-hardware/gpu/ge-vertex-pipeline/). A milestone is complete only when CPU tests pass and a matching hardware or trusted reference capture demonstrates expected output.
