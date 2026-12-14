# V33 — resident native textures and selective GPU allocation recovery

Based on V32 measured AOT replay. V32 cold/warm both rendered 2522 frames for
4800 guest VBlanks. Warm read 1,464,332,288 bytes over 5264 native texture
requests, despite a bank of 10,474,232 bytes (79 unique records). Warm wall
time was 592.97s versus cold 342.36s. Both showed the first playable area;
neither proves sustained combat or physical-console FPS.

## Changes

- Preserve the V32 binary bank format and content/descriptor keys. In V33,
  load a fitting bank into ordinary RAM with one sequential payload read;
  check each entry once. Subsequent GPU cache misses copy native bytes from
  the validated resident data. The maximum is 12 MiB, subject to remaining
  heap and a 12 MiB reserve for later allocations. If not enough RAM exists,
  admit each fitting record at most once, never re-read rejected entries,
  and return to the decoder for missing/invalid/oversized records.
- Optionally increase the linear arena to at most 20 MiB only when 64 MiB
  remains for the general heap; smaller budgets retain the prior policy.
  After initializing graphics, derive the texture budget from actual free
  linear space, capped at 14 MiB with headroom.
- Fence the GPU before reclaiming current-frame textures. Recover by
  evicting one least-recently-used allocation at a time until allocation
  succeeds, not by destroying the entire cache. Report evictions, forced
  evictions, texture peak bytes and allocation failures.
- Separate actual bank storage reads from served bytes, resident hits,
  rejected entries and preload time. A large served-byte count is not
  necessarily SD traffic. Existing PICA and AOT paths remain unchanged.
- Windows builder V33 defaults to 4 MiB ISO cache profile, with local
  resources and optional V32-format texture bank. No proprietary assets
  shipped in repository or builder.

## Tests

The synthetic host fixture makes a 79-record 10.35 MB bank, performs 5264
requests and verifies byte equality, one sequential storage read (when it
fits), bounded partial admission, zero-memory fallback, and rejection of a
corrupt record without repeated reads. CI performs ARM11 compilation and
matched AOT cold/warm replay; verifies storage bytes never exceed unique
bank size and rejects graphics allocation failures. Capture and the bank
are local to the runner and removed before diagnostic upload.

The full resident path trades normal RAM and boot time for reduced I/O.
It may not improve frames in a phase already limited by CPU/game logic.
Compare wall time including preload, GPU recoveries, failures, menu and
first playable area separately. Real New 3DS performance requires hardware
testing; old models should remain lower priority.
