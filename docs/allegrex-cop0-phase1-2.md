# COP0 subset — phase 1.2

Implemented in the portable Allegrex interpreter:

- A 32-entry COP0 register bank in the CPU state.
- `MFC0 rt, rd` (COP0 move-from).
- `MTC0 rd, rt` (COP0 move-to).
- `ERET`: restores PC from EPC (CP0 register 14), clears Status.EXL
  (Status register 12 bit 1), clears pending delay-slot state.
- Unit tests for Status transfer and ERET behaviour.

## Important limitations

This is a deliberately small instruction subset, not a complete COP0,
exception, interrupt, TLB, cache, or PSP kernel implementation. ERET currently
does not enforce guest privilege level because the core has no privilege model.
Unsupported COP0 encodings still report ReservedInstruction.

VFPU instructions remain unsupported and must not be silently approximated.
They require decoding Allegrex VFPU prefixes, vector register mapping,
swizzles, constants, saturation, and operation-specific floating-point
semantics. Implement them incrementally with independent opcode tests.

## Next integration requirements

- Define the PSP exception vector and precise Cause/EPC/BadVAddr updates.
- Preserve branch-delay state when recording EPC/BD for exceptions.
- Add CP0 register masks and side effects for PSP-relevant Status/Cause.
- Validate actual instruction coverage against disassembly of the user's
  decrypted ULUS10307 executable before enabling a game execution loop.
- Add VFPU opcode families only after confirming frequency in that executable.


## Precise exception capture — phase 1.3

The interpreter now records the first-level MIPS exception state when an
instruction faults:

- Cause.ExcCode for address-load/fetch, address-store, reserved instruction,
  overflow, syscall, and breakpoint faults.
- Cause.BD when the fault occurs in a branch delay slot.
- EPC points to the branch instruction when BD is set; otherwise it points
  to the faulting instruction.
- BadVAddr is updated for fetch/load/store address faults.
- Status.EXL is set and PC is redirected to the general exception vector
  (0x80000080), or the bootstrap vector (0xBFC00180) when Status.BEV is set.
- `clear_fault()` releases the interpreter's stop flag after the host has
  inspected or handled the trap. It does not erase CP0 state.

This remains a first-pass exception model, not a PSP MMU/kernel. TLB refill,
interrupt priority/masking, nested exceptions, coprocessor-unusable details,
and complete privilege semantics are not implemented. Misaligned store
classification and all address-error edge cases still need dedicated tests.


## PSP memory map foundation — phase 1.4

Added a bounded physical-memory bus for the portions of the PSP address space
needed to start loading and executing user modules:

- Main RAM: 32 MiB at 0x08000000.
- VRAM: 2 MiB at 0x04000000.
- Scratchpad: 16 KiB at 0x00010000.
- KSEG0/KSEG1 aliases normalize to the same physical regions.
- Little-endian 8/16/32-bit accessors and a ready-to-connect Allegrex Bus.

The map intentionally rejects unmapped addresses. It does not emulate MMIO,
the PSP TLB, cache behaviour, DMA, GPU registers, or memory protection. The
32 MiB RAM window is a capacity model; title-specific usable ranges and the
actual BOOT.BIN load/relocation layout still need validation.

The build now includes a separate memory-map regression test. A passing
compile/test run is required before treating this as integrated runtime work.
