# V32 — offline native texture experiment

Separate branch from V31. This is a compatibility-runtime optimization, not a new game
implementation. It uses only resources present in a user's local installation. No
captured or converted commercial resources are packaged in the builder or repository.

## What's changed

- Preserve V31's direct PICA200, AOT, native skinning and batching paths.
- Optional bounded, sorted native texture bank. Identity uses the existing GE content
  hash plus format, dimensions, stride, swizzle and CLUT state. On an existing GPU
  cache miss, try native tiles on demand before decoding and re-tiling the PSP data.
  Bad/missing records fall back to the original decoder; dynamic texture content is
  still handled by that path. Existing GPU cache hits do not read the SD again.
- Convert captured pixels on Windows/Python into PICA200's 8x8 Morton tile layout,
  including padding for small textures, vertical orientation and native color packing.
  Integrity and descriptor validation apply before use. Captures are limited to
  64 MiB and 2048 entries, and the bank to 128 MiB.
- Use power-of-two bit masks instead of modulo in the GPU texture path.
- Add separate counters for native cache hits/misses, bytes, errors and read time.
  Preserve original metrics; do not equate guest VBlanks with new rendered frames.

## Local workflow

1. Compile with the V32 Windows builder and a locally supplied PSP ISO. Copy the
   resulting 3DSX, resources directory and resources.index as instructed by the builder.
   The first run does not need a texture bank or an ISO on the SD.
2. Optional profiling run: create an empty v32-capture.flag in /3ds/psp-iso/.
   Reach representative scenes, then exit cleanly using START+SELECT. A new
   native-textures.raw is created only if one does not already exist.
3. Remove the flag, copy the capture beside the original ISO on your PC and rebuild V32.
   Alternatively run `python tools/psp_native_textures.py native-textures.raw native-textures.bin`.
   Copy native-textures.bin to /3ds/psp-iso/. Keep captures and banks local.
4. For an A/B comparison use a matched input trace and save state, without capturing.
   v32-reference.flag disables bank access (the V32 bit-mask optimization remains).
   Remove the flag for the warm run. Missing/corrupt entries use V31 decoding.

## Validation and boundaries

Host tests exercise C++ capture -> Python tile conversion -> C++ lookup across
four native pixel formats, exact tile bytes, and fallback for malformed/truncated
banks. CI builds the generic ARM11 binary and the Windows builder, and separately
runs a locally built AOT with cold and warm resources, matched input replay, bounded
guest-time QA and diagnostics. CI does not publish the AOT binary, ISO, raw capture
or native texture bank. A HUD candidate is not proof of a playable battle.

The bank is a profile-driven preprocessing path, not a universal parser of every
game-specific container. A cold run still performs the original decoding; GPU
cache misses may cost more if SD latency outweighs the CPU work avoided. Compare
actual menu and battle separately, and prioritize correctness over hit count. No
native FPS claim follows from host tests or emulator throughput alone.
