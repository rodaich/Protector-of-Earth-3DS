# V35 — GPU-resident model geometry

V34 did not improve the matched replay (9.12 presentations/s vs V33 9.21).
The normal backend already puts transform, skinning and lighting in the PICA200
shader. The next step is therefore avoiding preparation and copies of its inputs,
not replacing that shader with CPU math.

* Keep exact decoded vertex blocks of up to 8 vertices in a two-way associative
  GPU-visible region sharing the vertex arena's base. Full raw byte comparison,
  vertex descriptor, address, count and material protect against stale reuse.
  Mutable or colliding blocks fall back to the existing transient path. A slot
  referenced by the open GPU submission cannot be replaced before a fence.
  Morphing (>1 target) retains the original decoder.
* When linear memory permits, expand the arena to just under 1.75 MiB, keep
  1.25 MiB for transient draws and use the remaining space for resident model
  blocks. The 16-bit index cap remains intact; otherwise use the old arena.
* Write indices directly into the GPU index area and submit them there, instead
  of push-back followed by memcpy. Preserve the existing order and primitive
  expansion. Flush only the dirty resident range as well as transient/index
  ranges at the existing GPU submission boundary.
* Batch state excludes lighting data only when lighting is disabled, and UV
  transform data only for untextured draws. All shader transforms, depth, blend,
  scissor, texture descriptors and draw order stay intact. No primitive loss or
  approximate math is allowed.
* The builder uses the measured V34 AOT frequency histogram for the same BOOT
  hash by default (local matching user profile overrides). The 16 hottest
  generated units receive the existing exact-math O3 configuration. No
  game-specific code or assets are added by this profile.
* The existing Windows-local native texture bank and unpacked resources remain.
  This release does not claim to have decoded arbitrary model archive formats
  offline: resident geometry is prepared lazily from actual GE inputs.

Host tests verify mutation, collisions, fence protection, dirty range, stride
alignment and 100,000 randomized lookups. CI compiles with devkitARM and
performs the same matched cold/warm 4800 guest-VBlank Azahar replay. Compare
presentation rate in the fixed 2400–4800 window, draw counts, GPU memory,
resident hits/bytes and visual captures. Emulator measurements are not
physical hardware measurements.
