# Kurok / PSP-to-3DS port reuse audit

Date: 2026-12-06
Target: Ben10 PSP2CTR (PSP AOT runtime on New Nintendo 3DS)

## Executive result

The Kurok 3DS release is useful as a reference for how a Quake-derived PSP game was adapted to 3DS, but it is **not** a generic PSP executable loader or a PSP-to-ARM recompilation framework. The available 3DS release is described as a Kurok v0.4 port based on ctrQuake, with menu/UI changes and compatibility fixes. The Kurok PSP source repository contains Quake-derived PSP engine code (including PSP GU rendering), not a reusable implementation of arbitrary PSP Allegrex imports, module loading, or game-specific runtime behavior.

A more technically relevant comparative source is NZ:P's Vril engine: its repository explicitly unifies PSP and 3DS engine targets and contains separate platform backends for PSP and CTR. It demonstrates the correct architectural separation, but it is a Quake-derived engine and does not execute arbitrary PSP game binaries.

## Sources inspected

- Kurok 3DS description: https://www.gamebrew.wiki/Kurok_3DS
- Kurok PSP source: https://github.com/TheMrIron2/kurok
- ctrQuake source: https://github.com/masterfeizz/ctrQuake
- Vril engine: https://github.com/nzp-team/vril-engine
- Vril README and license: `README.md`, `LICENSE`
- Vril 3DS backend: `Makefile.ctr`, `source/platform/ctr/sys_ctr.c`, `in_ctr.c`, `snd_ctr.c`, `gl/gl_vidctr.c`
- Vril PSP backend: `Makefile.psp`, `source/platform/psp/main.cpp`, `gu/gu_psp.cpp`, `input.cpp`, `sound.cpp`, `thread.c`

## What transfers to Ben10 PSP2CTR

### 1. Keep guest PSP semantics separate from 3DS host services

Vril builds shared engine logic with separate PSP and CTR platform backends. Its PSP target uses PSP GU/GUM, PSP controller and PSP audio APIs; its CTR target uses libctru, HID, NDSP and a PICA/GL backend. This supports keeping the Ben10 guest-facing PSP HLE contract separate from the 3DS implementation beneath it.

For Ben10 this means:
- PSP imports continue to update PSP guest state and memory exactly as the game expects.
- 3DS HID, NDSP, filesystem, timing and Citro3D remain host-side adapters.
- Do not map a PSP import directly to a superficially similar 3DS API if return values, timing, buffer ownership or callback order differ.

### 2. Input mapping: use a state snapshot and edge detection

The PSP input backend in Vril samples a complete controller state, compares it with the previous sample, and emits press/release transitions. The CTR backend separately reads HID/Circle Pad/C-Stick and normalizes analog values. This is a useful behavioral model for Ben10's `sceCtrl` HLE:
- retain previous and current PSP button masks;
- preserve press and release edges, not only held state;
- normalize Circle Pad values into the PSP analog range;
- keep sampling timestamps and sampling mode behavior consistent;
- test simultaneous buttons, repeated reads, analog dead zones and release transitions.

Do not copy the Quake key bindings: Ben10's PSP button meanings must come from the game's own input usage.

### 3. Audio: separate guest mixing from host DMA submission

Vril's PSP and CTR backends expose the same engine audio contract but use different output APIs. Its CTR backend allocates linear memory, configures NDSP stereo PCM16, flushes the data cache and submits a wave buffer. This confirms the need for correctly aligned/cache-visible buffers and explicit sample-rate/channel/format configuration on 3DS.

For Ben10:
- keep PSP audio/SAS/ATRAC/MPEG semantics in HLE;
- convert final PCM into a bounded host queue or ring;
- flush cache for linear buffers before NDSP reads them;
- never let the NDSP callback block on guest emulation or filesystem work;
- instrument underruns, dropped chunks, queued frames and submitted frames.

The existing Ben10 NDSP worker/queue is closer to the required architecture than Vril's simple single looping buffer; do not replace it without measurements.

### 4. Rendering: PSP GU is not PICA200

Kurok/Vril PSP code uses PSP GU/GUM and PSP-specific VRAM/display-list conventions. Their CTR ports use a different renderer/backend. These implementations are useful for understanding the source engine's rendering contract, but they are not drop-in replacements for Ben10's PSP GE command processor.

Ben10 must continue translating PSP GE state and commands into Citro3D/PICA200. In particular, preserve:
- PSP GE command ordering and FINISH/SIGNAL behavior;
- PSP EDRAM address translation and texture/CLUT formats;
- vertex formats, index widths, matrix stacks and viewport/scissor semantics;
- depth, blend, alpha test, culling and texture combiners;
- synchronization between guest GE completion and host presentation.

A software renderer or Quake's GL backend cannot be substituted for these semantics without implementing the guest GE contract.

### 5. Threading and startup

Vril's PSP engine uses explicit thread lifecycle and cooperative shutdown. That is a useful contrast, but its PSP thread APIs and scheduling assumptions cannot be transplanted to 3DS. The Ben10 screenshot's last checkpoint was `ge-worker-create`, so the immediate test path remains the synchronous GE mode. The current builder branch defaults `BEN10_GE_WORKER_MODE=0`; the next device report must show `ge-worker-disabled` and progress beyond renderer registration before worker mode is reconsidered.

## Recommended Ben10 implementation order

1. Verify the synchronous GE path on device: `ge-worker-disabled` -> `hle-ge-renderer-complete` -> `first-frame-ready`.
2. Add a deterministic `sceCtrl` compatibility test matrix for edge/held/analog/timestamp behavior; compare it with actual game call sites rather than Quake bindings.
3. Validate NDSP with a known PCM test tone and queue metrics, then connect the guest SAS/audio output path.
4. Validate one GE primitive at a time with diagnostic patterns (clear, untextured triangle, textured triangle, depth, alpha, CLUT, indexed vertices) before enabling the full scene.
5. Keep worker threads optional until the synchronous path is stable; only then measure whether asynchronous batching improves frame time.

## Licensing and reuse boundary

Vril is GPL-2.0. Kurok/ctrQuake are Quake-derived projects with GPL notices in their source. This audit records architecture and behavioral requirements; it does not copy their implementation files into Ben10. Before incorporating any source code from those projects, review the target repository's licensing and the full upstream file-level notices. No Kurok game assets or proprietary content are included.

## Access limitation

The Google Drive archive URL supplied in the conversation could not be inspected as a binary archive through the available GitHub/source readers. This report is based on the public Kurok description and the public Kurok, ctrQuake and Vril source repositories. To audit the exact archive contents, attach the downloaded ZIP in the conversation.
