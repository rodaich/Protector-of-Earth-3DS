# Generic New 3DS runtime, V4

Hardware baseline: core 2 active, 92,090 GE records and 3,415 blocking drains;
accumulated drain wait about 69.8% of elapsed time. First 480 VBlanks:
24.15 per second with worker, 20.93 without (same profile). Not a gameplay FPS claim.

The CPU renderer preserves PSP-visible EDRAM, then native batches are forwarded
to PICA200. V4 keeps synchronization and guest-memory semantics, but validates
the texture span once per draw, reads live guest bytes without per-texel
address translation, and builds 4-/8-bit indexed palettes once per draw.
Unsupported or wrapping layouts keep the reference path. Other work:
precompute H.264 horizontal resampling indices, throttle repeated failed
MPEG audio opens, and log real ATRAC initialization errors. No codec success
or hardware speedup is assumed until measured.

Test V4 with Worker enabled by /3ds/psp-iso/ge-worker-enable.flag. Compare
Worker alone against the same V3 profile first, then optionally Worker + 8 MiB
cache + AOT O2; keep ISO and memory stick unchanged. If the worker fails,
remove the flag and use synchronous baseline. No ISO/assets are distributed.

Future phases:
- Record draw/rasterize, texel, vertex decode, queue/drain reason, GPU transfer
  and frame presentation costs separately. Fence only where guest reads or
  completion semantics require; never fake a completed GE list.
- Evaluate GPU-resident framebuffer tracking, dirty region readback and
  software fallback on actual guest readback/self-texturing. Do not simply
  turn off CPU writes; PSP EDRAM aliases must remain valid.
- Separate native vertex conversion from rasterization, reuse batches, and
  evaluate texture lifetime and GPU cache budgets.
- Offline builder: indexed sidecar resources generated locally from user
  input; preserve logical ISO offsets, validate hashes and support fallback.
  Only predecode immutable resources; dynamic textures/render targets and
  stateful audio need their runtime semantics. Preprocessing is distinct from
  simply embedding the disc image inside a 3DSX.

References:
- https://www.ppsspp.org/docs/settings/graphics/
- https://www.ppsspp.org/docs/psp-hardware/gpu/texture-cache/
- https://github.com/devkitPro/citro3d/blob/master/source/renderqueue.c
- https://github.com/devkitPro/libctru
