# PSP GE → PICA200 renderer: implementation and validation status

## Connected native path

The 3DS executable has a native game runner in `platform/3ds-ben10/main.cpp`. It initializes Citro3D/NDSP, verifies the exact ULUS10307 ISO by the BOOT.BIN SHA-256 used for AOT, relocates the PSP PRX into guest memory, registers generated AOT functions and PSP HLE services, mounts `disc0:` and `ms0:`, starts the root PSP thread, and runs the guest runtime.

During guest execution, the real P3P3DS GE queue is connected through `install_psp_ge_hle_renderer` to the Ben 10 GE adapter. The adapter decodes display lists and vertex streams, transforms/clips vertices, expands triangles/strips/fans/sprites/points/lines into triangles, decodes guest textures/CLUT, and forwards geometry/state to the Citro3D sink. The runner drives frame begin/end at the PSP display VBlank callback.

The Citro3D backend creates the top-screen target (400x240), uploads PSP textures into PICA tiled RGBA8 textures, maps the supported texture combiner/filter/wrap, scissor, depth, alpha-test and blend subsets, batches triangles into a VBO, and flushes batches without dropping geometry. Lower-screen HUD rendering is not yet implemented.

## Automated validation

- Host CTest covers GE command execution, transforms, primitive expansion, texture decode and HLE/runtime behavior.
- The GE runtime test now emits a deterministic synthetic multi-mesh action-scene fixture (sky, ground, ridgelines and a simple character silhouette) through the actual PSP GE display-list decoder and transform frontend, then rasterizes the emitted triangles into a reference PPM.
- The native PICA sink records submitted triangle/vertex counts alongside draw, texture, depth and scissor telemetry in `ge-calibration-report.txt` on hardware.
- These tests prove the host geometry path and compile/integration contracts. The synthetic image is not a captured Ben 10 scene and does not prove pixel-perfect game rendering.

## Remaining blockers and limitations

1. Full game execution must reach a scene that submits GE primitives. Missing PSP imports, unsupported Allegrex/VFPU behavior, thread/scheduler gaps or game-specific initialization can stop execution before any scene appears.
2. The GE→PICA mapping is not pixel-perfect yet. PSP-specific edge cases, partial alpha masks, unsupported blend factors/equations, texture formats/CLUT corner cases, lighting/fog and render-to-texture behavior still require differential tests against actual game output.
3. No automated New Nintendo 3DS XL screenshot/capture is available in CI. Host simulation cannot validate PICA200 timing, memory pressure, frame pacing or the 30 FPS floor.
4. The lower-screen PSP-style HUD and controls layout remain separate work; the current native target is the upper screen.

## Next acceptance gates

- Run the ISO-derived 3DSX on a New 3DS XL and inspect `sdmc:/3ds/ben10/boot-report.txt` plus `ge-calibration-report.txt`.
- Require non-zero `draws`, `triangles_emitted`, `vertices_submitted` and `prim_*` counters from a real game scene before calling the game renderer operational.
- Capture a real frame and compare geometry, textures, depth, blending and scissor behavior.
- Measure sustained frame pacing on hardware; target 60 FPS, hard minimum 30 FPS. Never infer FPS from CI or host simulation.

The synthetic host scene is a renderer regression fixture only. It must never be described as a playable game screenshot.


## PSP VBlank callback bridge

The Ben 10 HLE profile now overrides the PSP display VBlank wait imports and dispatches enabled InterruptManager subinterrupt registrations for PSP interrupt 30. Each callback is entered as guest code through ThreadManager::call_guest with the PSP subinterrupt number in register $a0 and the registered opaque argument in $a1; the original display wait is completed after the guest callback returns. The CB and multi-frame wait variants are covered. Interrupt callbacks are masked while a handler is executing, then the previous CPU interrupt-enable state is restored. This is a virtual VBlank delivery bridge driven by the game's display-wait calls, not a claim that the 3DS hardware is raising native PSP IRQs. Host tests verify the callback transfer context; hardware timing, nested interrupt behavior, and gameplay progress still require New 3DS XL validation.
