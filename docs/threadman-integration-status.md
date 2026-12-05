# ThreadMan integration status for Ben 10

This note records the current boundary between the reusable P3P3DS ThreadMan
implementation and the separate Ben 10 Allegrex interpreter.

## Existing implementation reused by the PSPRecomp path

`register_psp_hle_modules()` registers the reusable
`ThreadManForUser` module from the pinned P3P3DS dependency. Its
`ThreadManager` already models:

- Thread creation/start, scheduling, priorities, exit, suspend/resume and
  thread status.
- Callback creation, notification, deletion, callback dispatch and callback
  return.
- Virtual time, delays, sleeps, timeout expiry and blocking/wakeup.
- Semaphores, event flags, mutexes and lightweight mutexes.
- A deterministic virtual clock and callback-aware wait paths.

The Ben 10 extra-service layer also registers
`ThreadManForUser::sceKernelGetSystemTime` (NID `0xDB738F35`) using the same
virtual clock.

These registrations belong to the PSPRecomp `Runtime` /
`AllegrexContext` execution path. They are not yet connected to
`ben10::allegrex::PspMachine`, whose `Cpu` and `PspMemory` APIs are a
separate interpreter/runtime.

## Newly implemented status-query services

Two of the audited ThreadMan imports now have concrete PSPRecomp HLE handlers in `runtime/ben10/ben10_hle_services.cpp`:

- `sceKernelReferSemaStatus` (`0xBC6FEBC5`): writes the PSPSDK `SceKernelSemaInfo` 56-byte structure, including name, attributes, initial/current/maximum counts and waiter count.
- `sceKernelReferEventFlagStatus` (`0xA66B0120`): writes the PSPSDK `SceKernelEventFlagInfo` 52-byte structure, including name, attributes, initial/current patterns and waiter count.

Both handlers validate the guest output range and caller-provided structure size, and return the corresponding unknown-object error for invalid UIDs. A CTest regression target covers successful reads, field offsets, invalid IDs and undersized buffers. These handlers are registered only on the PSPRecomp `Runtime` path. They do not yet connect the separate `PspMachine` interpreter or establish that the Ben 10 call sites use the expected ABI.

## Ben 10 BOOT.BIN imports still missing

The static audit identifies these ThreadManForUser imports without a
same-library upstream registration:

| NID | Candidate API | Current status |
|---|---|---|
| `0xD13BDE95` | `sceKernelCheckThreadStack` | Not registered |
| `0x2A3D44FF` | `sceKernelGetCallbackCount` | Not registered |
| `0x383F7BCC` | `sceKernelTerminateDeleteThread` | Not registered |
| `0x64D4540E` | `sceKernelReferThreadProfiler` | Not registered |
| `0x6652B8CA` | `sceKernelSetAlarm` | Not registered |
| `0x7E65B999` | `sceKernelCancelAlarm` | Not registered |
| `0xA66B0120` | `sceKernelReferEventFlagStatus` | Not registered |
| `0xBC6FEBC5` | `sceKernelReferSemaStatus` | Not registered |

Names are resolved candidates for the exact import NIDs, not proof that the
runtime behavior or firmware ABI has been reproduced.

## Safe implementation sequence

1. Add status-query APIs to the existing ThreadManager for callback count,
   event-flag status and semaphore status. Define exact guest structure
   layouts and validate their size fields and output memory before writing.
2. Implement alarm objects in ThreadManager using the existing virtual clock.
   Preserve callback execution on the owning guest thread; do not invoke guest
   callbacks directly from host code.
3. Implement terminate-and-delete using the scheduler's normal thread teardown
   path, including waiter release and object cleanup. Do not alias it to
   `delete_thread` unless termination semantics are equivalent.
4. Keep thread profiler and stack-check behavior explicitly unsupported until
   their PSP-visible semantics are established from title call sites or
   authoritative kernel documentation.

## Critical integration blocker

Do not copy the ThreadManager's HLE lambdas into the low-level PspMachine
syscall registry. The former handlers require `Runtime`, `GuestMemory`,
scheduler switching, guest callbacks and wait continuations. A synchronous
`Cpu *` syscall callback cannot safely emulate those operations.

The next architectural step is a unified execution context or an adapter that
owns the CPU, memory, scheduler and continuation state. Until that exists,
the PspMachine exact-code syscall registry remains a low-level diagnostic
mechanism, not the dispatch path for the title's HLE imports.

## Validation required

For each newly implemented import, add tests for:

- Exact library/NID resolution and collision handling.
- PSP argument registers and signedness.
- Guest structure size, alignment, bounds and output fields.
- Error codes and invalid object IDs.
- Scheduler state transitions, timeout and callback behavior.
- The real Ben 10 call site before marking the import title-compatible.
