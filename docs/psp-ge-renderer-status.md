# PSP GE to PICA200 renderer: staged implementation

## Implemented and tested

- Bounded linear command-word audit in `poe_ge`.
- Bounded display-list executor in `poe_ge_exec` with caller-provided PSP address translation and memory reads.
- CALL/RET stack, unconditional JUMP, END termination, command budget and call-depth budget.
- Invalid/misaligned target, memory fault, stack underflow/overflow and command-limit reporting.
- BJUMP is explicitly rejected until SIGNAL/condition semantics are implemented.
- VTYPE layout calculation and bounded decoding for UV, color (5650/5551/4444/8888), normals and positions, including signed 8/16-bit and float components.
- Vertex stride and each attribute offset are calculated with overflow checks; indexed vertex reads are bounds-checked.

The address resolver is injected by the PSP memory/runtime layer. This avoids assuming that the low 24-bit command payload is a complete host pointer and lets the future implementation correctly apply PSP BASE/OFFSET state.

## Not yet a renderer

Vertex layout and attribute extraction are now available, but there is still no primitive assembly, matrix-state command mapping, clipping, texture decoding, PICA200 state mapping, Citro3D submission, or image-equivalence test. The integer attribute values are exposed in source numeric units; per-game fixed-point scaling still needs confirmation. The module executes bounded display-list control flow only. No claim of game rendering or visual equivalence is made.

## Next milestones

1. Implement PSP GE address BASE/OFFSET and SIGNAL/BJUMP semantics against the runtime memory map.
2. Decode VTYPE and vertex/index streams safely, including PSP packed formats.
3. Implement GUM matrix state, clipping, viewport/scissor and depth conversion.
4. Map texture formats/swizzle, palette, wrap/filter and texture combiners.
5. Map lighting, blending, alpha/depth/stencil tests and primitive assembly.
6. Submit converted batches through Citro3D and compare deterministic captures.

A milestone is complete only when CPU tests pass and a matching hardware or trusted reference capture demonstrates expected output.
