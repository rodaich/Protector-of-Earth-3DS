# Ben 10 HLE implementation backlog

Source: the reproducible static audit of the decrypted Ben 10: Protector of
Earth `BOOT.BIN` sample, SHA-256
`054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee`.
The audit report is distributed as `Ben10-HLE-Coverage.json` in the
`ben10-builder-v0.2.12-prealpha` release.

## Current audit totals

| Classification | Imports | Interpretation |
|---|---:|---|
| Same-library upstream HLE candidate | 136 | Candidate only; ABI and behavior still need title validation |
| Ben 10-native handler compiled | 18 | Compiled and host-tested where covered; game execution remains unverified |
| No same-library handler candidate | 35 | Implementation or a verified compatible source is required |
| P3P-specific registration | 6 | Do not reuse without removing title-specific behavior |
| **Total** | **195** | Static BOOT.BIN imports only |

This backlog deliberately does not treat global NID names as proof of API
identity. Names below are catalog candidates and must be checked against
call-sites, firmware expectations, argument layout, memory side effects and
return conventions.

## Unmatched imports

### sceAtrac3plus (11)

- `0x5D268707` sceAtracGetStreamDataInfo
- `0x61EB33F5` sceAtracReleaseAtracID
- `0x6A8C3CD5` sceAtracDecodeData
- `0x7A20E7AF` sceAtracSetDataAndGetID
- `0x7DB31251` sceAtracAddStreamData
- `0x83BF7AFD` sceAtracSetSecondBuffer
- `0x83E85EA0` sceAtracGetSecondBufferInfo
- `0x868120B5` sceAtracSetLoopNum
- `0x9AE849A7` sceAtracGetRemainFrame
- `0xE88F759B` sceAtracGetInternalErrorInfo
- `0xFAA4F89B` sceAtracGetLoopStatus

### ThreadManForUser (7)

- `0xD13BDE95` sceKernelCheckThreadStack
- `0x383F7BCC` sceKernelTerminateDeleteThread
- `0x64D4540E` sceKernelReferThreadProfiler
- `0x6652B8CA` sceKernelSetAlarm
- `0x7E65B999` sceKernelCancelAlarm
- `0xA66B0120` sceKernelReferEventFlagStatus
- `0xBC6FEBC5` sceKernelReferSemaStatus

### sceGe_user (2)

- `0x4C06E472` sceGeContinue
- `0xB448EC0D` sceGeBreak

### InterruptManager (3)

- `0xCA04A2B9` sceKernelRegisterSubIntrHandler
- `0xD61E6961` sceKernelReleaseSubIntrHandler
- `0xFB8E22EC` sceKernelEnableSubIntr

### IoFileMgrForUser (3)

- `0x54F5FB11` sceIoDevctl
- `0x779103A0` sceIoRename
- `0x0FACAB19` sceIoWriteAsync

### StdioForUser (0 — implemented)


### sceCtrl (0 — implemented)


### scePower (0 — callback slot registration implemented)

### sceUmdUser (2)

- `0x4A9E5E29` sceUmdWaitDriveStatCB
- `0x6AF9B50A` sceUmdCancelWaitDriveStat

### ModuleMgrForUser (4)

- `0x2E0911AA` sceKernelUnloadModule
- `0xF0A26395` sceKernelGetModuleId
- `0x8F2DF740` unresolved in the pinned global NID catalog
- `0xD1FF982A` sceKernelStopModule

### Other libraries (3)

- `sceUtility / 0xE49BFE92` sceUtilityUnloadModule
- `sceSuspendForUser / 0x3E0271D3` sceKernelVolatileMemLock
- `sceSuspendForUser / 0xA569E425` sceKernelVolatileMemUnlock

## P3P3DS title-specific registrations (6)

These are not counted as reusable upstream matches. They require inspection
and a Ben 10-specific implementation or proof that the upstream behavior is
generic before any reuse.

- `sceUtility / 0x2A2B3DE0` sceUtilityLoadModule
- `sceImpose / 0x36AA6E91` sceImposeSetLanguageMode
- `LoadExecForUser / 0x4AC57943` sceKernelRegisterExitCallback
- `ModuleMgrForUser / 0xD8B73127` sceKernelGetModuleIdByAddress
- `ModuleMgrForUser / 0x50F0C1EC` sceKernelStartModule
- `ModuleMgrForUser / 0x977DE386` sceKernelLoadModule

## Suggested implementation order

1. **ThreadMan and InterruptManager:** establish callback, alarm, semaphore,
   event-flag and sub-interrupt behavior on the actual PSP call sites. These
   services affect scheduling and can deadlock the game if stubbed incorrectly.
2. **ModuleMgr and LoadExec:** support dynamic PRX lifecycle only after module
   loading, relocation, exports and start/stop argument conventions are modeled.
3. **sceGe_user:** connect enqueue/continue/break semantics to a GE list scheduler;
   a static command decoder is not a substitute for list lifecycle and interrupts.
4. **IoFileMgr and UMD:** provide asynchronous completion and device-control
   semantics over the extracted ISO filesystem.
5. **sceAtrac3plus:** identify the game's exact audio data path and implement
   decode/stream-buffer behavior; do not return success without producing audio
   and correct frame/loop state.
6. **Power and utility:** implement the remaining smaller service surfaces
   against the game's observed call patterns; controller and stdio basics are now covered.

## Validation gates

- Resolve each import from the exact library and NID pair, not a global name.
- Record firmware assumptions and verify the PSP ABI at call sites.
- Add deterministic host tests for registers, memory writes, return values,
  error paths and state transitions.
- Keep unknown or unimplemented imports as explicit traps. Do not silently
  return success.
- Test the integrated PSP runner before claiming title compatibility.
- Imports in dynamically loaded PRXs are not included in this BOOT.BIN-only
  count and must be audited as those modules become available.

## Runtime additions after the reference backlog

- `sceCtrlSetSamplingCycle` (`sceCtrl/0x6A2774F3`) now validates the PSP-supported 0 or 5555–20000 microsecond values and returns the previous setting.
- `sceCtrlGetIdleCancelThreshold` (`sceCtrl/0x687660FA`) now writes the configured idle thresholds through optional guest pointers with alignment and range validation.
- `sceKernelStdin/Stdout/Stderr` now return the fixed PSP standard descriptor IDs 0/1/2.
- `sceKernelGetCallbackCount` now returns the pending notification count for a valid callback UID and the PSP unknown-callback error for invalid IDs.
- `scePowerRegisterCallback` now validates callback UIDs, supports slots 0–15 and auto-allocation with slot `-1`; power-event delivery is still not simulated.
- The 3DS Circle Pad is scaled from its signed hardware range to the full PSP `SceCtrlData` 0–255 axis range, retaining the center value 128.
- PSP `sceAudio` PCM output is routed to NDSP with independent queues for the eight normal channels plus SRC channel 8. Each ring is sized for one maximum PSP channel buffer. NDSP queue saturation is counted in the boot report.
- This does **not** implement ATRAC3plus decoding. The eleven `sceAtrac3plus` imports remain unresolved; compressed game music cannot be claimed to work until the codec and streaming-buffer ABI are implemented and tested.
- Allegrex `BREAK` code 7 now has a precise decoder classification and fail-stop AOT lowering. It is not NOPed or skipped; actual exception-vector delivery remains pending.


### Newly implemented since the original audit

- `sceCtrlSetSamplingCycle` and `sceCtrlGetIdleCancelThreshold`.
- `sceKernelStdin`, `sceKernelStdout`, and `sceKernelStderr` (fixed PSP file IDs 0, 1, 2).
- `sceKernelGetCallbackCount` (pending notification count; invalid callback UID returns the PSP unknown-callback error).
- `sceKernelExitGame` and `scePowerGetCpuClockFrequencyInt` were already added in the prior native HLE pass.
- The GE module already provides list enqueue and enqueue-head; `sceGeBreak`/`sceGeContinue` remain fail-stop until the GE manager has asynchronous pause/resume semantics.

## Current runtime boundary

The native runner now loads the audited PSP PRX into guest memory, applies relocations, registers generated AOT functions, attaches the reusable PSP HLE modules, and routes PSP GE list execution through the Ben 10 GE-to-PICA200 frontend. This is still an early execution profile: first boot/gameplay has not been verified on a New Nintendo 3DS XL, dynamic PRX imports and ATRAC3plus decoding remain incomplete, and a successful compile is not evidence of playability. CIA remains gated on a real console boot.

## Status update: ThreadMan status queries

The two imports `ThreadManForUser::sceKernelReferEventFlagStatus` (`0xA66B0120`) and `ThreadManForUser::sceKernelReferSemaStatus` (`0xBC6FEBC5`) now have PSPRecomp HLE handlers with PSPSDK-sized guest structures, bounds/size validation, invalid-UID errors and a CTest regression target. They should no longer be treated as completely unimplemented in runtime planning. Title-callsite validation and integration with the separate Allegrex `PspMachine` remain pending.


## First-boot diagnostics update

The native 3DS runner now enables bounded PSPRecomp runtime events and writes
the following records to `sdmc:/3ds/ben10/boot-report.txt` after guest stop:

- `hle_hit`: library, NID, import stub PC and guest thread for each sampled
  static or dynamic HLE invocation.
- `missing_hle`: unresolved static import details when the generated wrapper
  reaches the runtime resolver.
- `stop`: the first runtime stop reason, including missing dynamic imports.
- `allegrex_break`: exact BREAK instruction PC, 20-bit code and instruction
  word, before the runtime stops safely.

The report is bounded: up to 256 HLE hits, 128 missing-HLE events, 64 BREAK
sites, 64 other unsupported instructions and 8 stop events, with a total
runtime event budget of 768. Guest transfer tracing is disabled to avoid
flooding the SD report.

BREAK remains deliberately fail-stop. It is decoded as an Allegrex exception,
not a branch or NOP, and its code/site are now retained in the report. The
runtime does not yet model PSP CP0 exception state, EPC/Cause/Status or verified
PSP exception-vector dispatch; claiming that BREAK is fully handled would be
incorrect. The pinned reference audit (artifact from run 47027431502) resolves all 28
candidates to the same instruction word `0x000001CD`, i.e. Allegrex
`break 7`. Their PCs are:

```
0x088C7650
0x088DA0AC 0x088DA10C 0x088DA1A8 0x088DA22C
0x088DA28C 0x088DA30C 0x088DA374 0x088DA494
0x088DA4F4 0x088DA66C 0x088DA6CC 0x088DA74C
0x088DA7D0 0x088DA830 0x088DA8B0 0x088DA918
0x088DAA38 0x088DAA98 0x088DABEC 0x088DAC44
0x088DACDC 0x088DAD5C 0x088DADB4 0x088DAE2C
0x088DAE90 0x088DAFC4 0x088DB02C
```

All 28 are classified as actionable code, not embedded data. The first
hardware report will establish whether these sites are actually reached during
boot and whether the runtime stop is caused by one of them. Their identical
code value alone is not proof that they can be skipped safely.

The 3DS build now retains the runtime event implementation by not defining
`PSPRECOMP_NO_FRONTIER_DIAGNOSTICS`. This has diagnostic and code-size/runtime
cost; event limits keep collection bounded. No HLE stub is silently replaced
with success, and unresolved services continue to stop with their original
error reason.
