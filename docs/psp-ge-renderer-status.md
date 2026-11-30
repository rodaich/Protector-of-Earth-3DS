# PSP GE to PICA200 renderer: staged implementation

## Implemented in this stage

The portable poe_ge module performs a bounded CPU-side audit of linear PSP GE command words. It extracts opcode counts, vertex/index address payloads, vertex-type payloads, primitive type/count, and END/FINISH markers. It rejects invalid arguments and enforces a caller-supplied command limit. It is independent of Citro3D and can be tested on desktop CI.

## Explicit limitations

This is not a GE display-list executor or renderer. It does not follow JUMP/BJUMP/CALL/RET, resolve PSP segmented addresses, decode vertex formats, transform or clip vertices, process materials, or submit PICA200 draw calls. Control-flow commands are counted and left for the address-space-aware runtime. No claim of visual equivalence or on-device rendering is made.

## Next milestones

1. Resolve GE BASE/OFFSET and list control flow against emulated PSP memory.
2. Decode VTYPE, VADDR/IADDR and indexed/non-indexed vertex streams safely.
3. Implement GUM matrix state, clipping, viewport/scissor and depth conversion.
4. Map texture formats/swizzle, palette, wrap/filter and texture combiners.
5. Map lighting, blending, alpha/depth/stencil tests and primitive assembly.
6. Submit converted batches through Citro3D and compare deterministic captures.

A milestone is complete only when CPU tests pass and a matching hardware or trusted reference capture demonstrates expected output.
