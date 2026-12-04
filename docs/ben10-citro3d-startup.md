# Ben 10 PSP GE → Citro3D startup integration

This is the integration contract used by the native 3DS game runner in
`platform/3ds-ben10/main.cpp`. The standalone GE test is only a harness; its
synthetic scene is not a Ben 10 gameplay capture.

## Startup

After the application has initialized Citro3D and created the top-screen
render target:

```cpp
PoeGeC3DRenderer ge_renderer{};
if (!poe_ge_c3d_init(&ge_renderer, 65536)) {
    return false; // Fail startup cleanly; do not install an uninitialized PICA sink.
}
ben10::PspGeC3DStartupContext ge_context{};
ge_context.renderer = &ge_renderer;
ge_context.target_width = 400;
ge_context.target_height = 240;
ge_context.depth_test = 1;
if (!ben10::register_psp_hle_modules_citro3d(runtime, kernel, ge_context)) return false;
```

The helper registers the reusable PSP HLE modules and installs
a telemetry wrapper around `poe_ge_c3d_emit_triangle` as the GE renderer sink. The GE manager's real
`sceGeListEnQueue`, `sceGeListEnQueueHead`, sync and stall paths then invoke
the installed renderer.

## Frame lifecycle

For each game frame, with the target already created:

1. `poe_ge_c3d_begin_frame(&ge_renderer, top_target)` begins the Citro3D frame
   and retires textures from the previous completed frame.
2. Run the guest CPU/HLE work until the game reaches its frame/presentation
   boundary. Each GE draw invokes the state callback before its primitive.
3. The callback decodes the current guest texture (including PSP CLUT and DXT
   formats), hashes the bytes/palette, uploads only on content change, applies
   texgen/filter/wrap/TFUNC/depth/scissor, and binds the texture.
4. The callback flushes the previous primitive before changing state, so
   vertices are not accidentally drawn with the last primitive's texture or
   depth state.
5. `poe_ge_c3d_end_frame(&ge_renderer)` flushes the last batch and ends the
   frame. Texture replacements are retained until the next begin-frame wait,
   avoiding freeing a texture while the GPU may still read it.

The `PspGeHleTextureView` pixel pointer is valid only during the callback.
Copy/upload it synchronously; do not retain the pointer.

## Primitive conversion

The HLE adapter expands PSP sprites (two corner vertices), points and line
segments/strips into triangles before calling the same PICA sink. Points and
lines currently use a one-PSP-pixel footprint. Triangles, strips and fans keep
their winding/assembly paths.

## Depth, scissor and calibration

- PSP screen depth is kept in its post-viewport 0..65535 range and mapped to
  PICA's [-1, 0] range as `-z / 65535`, matching the reference P3P3DS
  screen-projection mapping.
- PSP ZTEST function values are passed through in the same enum order as the
  reference P3P3DS backend; they are not reversed a second time.
- PSP scissor coordinates are inclusive. The maximum corner is converted to
  an exclusive Citro3D edge; the 480x272 rectangle is scaled to the selected
  render-target dimensions using floor for the minimum and ceil for the
  exclusive maximum.

The startup context accumulates draw/primitive, texture, depth-test and scissor
ranges. Call `psp_ge_c3d_write_calibration_report(file, ge_context)` after
running a real game scene to save the observed ranges. The mapping above is
reference-derived, not yet calibrated against Ben 10 scenes on a New 3DS XL:
the native runner invokes this startup helper, but there is still no
automated New 3DS XL capture of the title's actual scenes.
