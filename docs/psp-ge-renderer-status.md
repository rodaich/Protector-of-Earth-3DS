# PSP GE to PICA200 renderer: staged implementation

## Implemented and host-tested

- Bounded display-list executor, address-state resolution, CALL/RET, JUMP/BJUMP contracts, SIGNAL/FINISH markers and command budgets.
- VTYPE layout and bounded UV/color/normal/position/index/weight decoding; PSP unsigned bone-weight scales and CPU skinning against up to eight 4x3 bone matrices.
- WORLD/VIEW/PROJ/TGEN and eight BONE matrix register streams; MVP composition, viewport decode and homogeneous clipping.
- Optional PRIM-to-CPU-triangle pipeline with host memory-reader and triangle callback contracts.
- SCISSOR1/SCISSOR2 decode packed 10-bit X/Y coordinates and track whether both endpoints were written.
- NEARZ/FARZ retain their 16-bit register values and validity. Target depth conversion and depth testing remain backend work.
- Texture/CLUT register capture: TBP0-7, TBW0-7, TSIZE0-7, CBP/CBW, TMAP, TPF, CLOAD, CLUT, TFILTER, TWRAP and TFUNC. Texture base registers are aligned to 16 bytes. This stage only records values; it does not access guest texture memory or perform sampling.
- Regression tests cover scissor/depth bitfields, validity, texture level capture and CLUT address alignment.

## Limitations

This remains a CPU geometry frontend, not a functioning game renderer. Scissor/depth and texture/CLUT work is register-state capture only, not rasterization or PICA200 application. Texture decode/swizzle, CLUT expansion, filtering, wrapping, texture generation mode, through-mode, morph blending, float24 arithmetic throughout the transform/lighting pipeline, Citro3D submission and visual comparison are not implemented.

The GE command-float decoder converts 24-bit values to IEEE single precision for register/matrix capture. The arithmetic pipeline still uses host float and is not bit-exact.

## Next milestones

1. Implement documented through-mode, texture-coordinate generation and remaining raster state using reference-backed opcode semantics.
2. Add morph-target vertex streams and weighted morph blending using the documented VTYPE morph count/layout.
3. Implement PSP float24 arithmetic primitives and route GE transform/lighting math through them, with boundary and differential tests.
4. Resolve texture/CLUT guest addresses through the PSP memory map; decode PSP formats and swizzle rules.
5. Implement filtering/wrapping/combiner semantics and map GE state to Citro3D/PICA200.
6. Submit clipped triangle batches to Citro3D and validate on hardware; preserve the existing harness unchanged.
7. Connect GE guest-memory reads and display-list execution to the loaded PSP module and runtime scheduler.
8. Continue exact-library/NID HLE coverage, real CPU context switching, and reference-backed VFPU instruction decoding.

## Alpha-test state mapping

The GE HLE state decoder now captures ATE enable and ATST function/reference/mask. The Citro3D backend maps the exact full-byte mask case to PICA's native alpha test, and reduces the zero-mask case to ALWAYS/NEVER where mathematically exact. Partial alpha masks are not equivalent to PICA's unmasked native comparison and are currently left unsupported rather than silently treated as full-mask comparisons. This needs a shader-side masked compare or a separately validated fallback.

## Common alpha-blend mapping

The PICA200 backend now also captures ABE/ALPHA state and maps the common exact subset: ADD, SUBTRACT, REVERSE_SUBTRACT, MIN and MAX equations with OTHER_COLOR/inverse OTHER_COLOR, SRC_ALPHA/inverse SRC_ALPHA, and DST_ALPHA/inverse DST_ALPHA factors. Unsupported PSP double-alpha factors, FIX factors (separate source/destination constants), and ABS-difference equation are not silently approximated; the current backend uses source replacement for those unsupported combinations. Host GE HLE tests verify SRC_ALPHA / ONE_MINUS_SRC_ALPHA state propagation.

## Native PICA200 batch reliability update

The Citro3D triangle sink now flushes a full vertex batch before accepting the next triangle, rather than silently discarding geometry after the VBO reaches capacity. Flushes preserve the currently-bound state and draw order; the GE renderer still flushes at texture/state transitions and frame end. This addresses a bounded-buffer correctness issue, not GPU performance validation. Alpha/blend/fog/culling mappings and visual parity still need further implementation and on-device comparison.

References: PSP developer documentation for SCISSOR1/2 and NEARZ/FARZ (https://hitmen.c02.at/files/yapspd/psp_doc/chap11.html); emuDocs GE texture and CLUT register descriptions (https://emudocs.layle.dev/PSP/GE/). Register decoding is not a claim of pixel rendering.
