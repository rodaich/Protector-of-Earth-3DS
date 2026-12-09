# PSP machine integration status

## PT_LOAD handoff boundary

The host-side `tools/psp_prx_loader.py` remains responsible for parsing the
PSP ELF/PRX, applying relocations and producing relocated PT_LOAD byte images.
The portable `ben10::allegrex::PspMachine` consumes those images through
`load_segment(address, file_data, file_size, memory_size, flags)`.

The `flags` argument uses the ELF program-header bit layout. In particular,
PF_X (bit 0) marks executable segments. The machine records each successfully
loaded range, rejects overlapping ranges, zero-fills the BSS tail, and refuses
to start unless the entry point is aligned, mapped, and contained in an
executable loaded segment. This prevents a mapped data region or an arbitrary
address in PSP RAM from being accepted as an entry point.

## Current boundary and limitations

- The machine does not yet parse the JSON relocation report or open segment
  files itself. The Windows host/runner still needs to hand the exact segment
  bytes and ELF p_flags to this API.
- The provisional load base remains unverified against the title's real module
  loader and firmware behavior.
- The Allegrex core implements only a subset of the ISA. VFPU, COP1/COP2,
  LL/SC, TLB behavior and several Allegrex-specific operations remain gaps.
- `Bus::syscall` is now routed into the PSPRecomp/P3P3DS HLE registry by
  `ben10::PspMachineHleBridge` (`runtime/ben10/psp_machine_hle_bridge.*`).
  The bridge moves user RAM into the HLE `GuestMemory` (one shared buffer;
  scratchpad/VRAM/I/O stay on `PspMemory`), syncs GPR/HI/LO/PC both ways around
  each HLE call, and rewrites each imported NID stub as `jr $ra; syscall <code>`.
  Stubs come from a `B10I 1` manifest produced by `tools/pack_psp_imports.py`.
  Unbound syscall codes and NIDs without a handler fault with diagnostics
  (`stats().last_unbound_code`) instead of silently returning.
- HLE handlers that block or switch threads still assume the AOT scheduler;
  module loading, thread scheduling, callbacks, interrupts, UMD I/O, audio and
  GE command submission are not yet driven from this machine.
- A bounded `run()` budget ending without a fault means only that the
  instruction budget was consumed. It is not proof of boot or game progress.

## Regression coverage

`tests/psp_machine_test.cpp` verifies executable-entry acceptance, rejection
of an entry in a non-executable PT_LOAD, overlap rejection, BSS zero-fill,
basic instruction execution and rejection of invalid/empty segments.

The PSPRecomp workflow builds `ben10_psp_machine_test` and runs it through
CTest. Hardware or trusted PSP-reference validation is still required before
claiming that the game boots.


## Explicit PSP entry context

The portable machine now has an overload accepting `entry`, `$gp` and `$sp`.
The entry must still lie inside an executable loaded PT_LOAD segment. A nonzero
GP must be mapped; a nonzero SP must be 8-byte aligned and have at least 16
mapped bytes below it. On successful start, registers `$gp` (r28) and
`$sp` (r29) are initialized. The legacy `start(entry)` path remains available
and leaves both registers at zero so existing harness/tests are unchanged.

The host-side loader must still supply title/firmware-validated GP and stack
values. This API does not guess a stack layout or assert that the provisional
Ben 10 load base is correct.


## Memory safety refinement

The memory bus now uses separate const and mutable region lookups; read-only
queries no longer cast away constness. Aligned 16/32-bit reads and writes
validate the complete byte range before touching memory, avoiding wrapped
address arithmetic and partial cross-region operations. Bulk segment writes
and BSS zeroing use the same whole-range validation. A dedicated
`contains_ram()` predicate distinguishes main RAM from VRAM/scratchpad and
is used to validate nonzero startup GP and SP values.

Regression tests cover KSEG0 aliases, 32-bit address overflow, null bulk
buffers, exact little-endian bulk operations, BSS zeroing and rejection of a
range that crosses the end of RAM.
