# Allegrex core: integer execution foundation

This is a standalone, bus-driven interpreter for the integer CPU subset used
as a validation and diagnostic component alongside PSPRecomp. It is not yet
the execution engine for the full Ben 10 title and does not claim to boot the
game.

## Implemented

- 32 GPRs with hard-wired r0, HI/LO and an instruction counter.
- MIPS-I integer arithmetic, shifts, comparisons, signed/unsigned multiply and
  divide, immediate operations and byte/halfword/word memory access.
- Conditional branches (including BLTZAL/BGEZAL link semantics), jumps/calls, JALR destination handling and one real delay slot.
- Little-endian LWL/LWR/SWL/SWR merge operations.
- Selected MIPS32/Allegrex integer extensions:
  - ROTR/ROTRV, MOVZ/MOVN;
  - SPECIAL2: MADD/MADDU, MUL, MSUB/MSUBU, CLZ/CLO;
  - SPECIAL3: EXT/INS, WSBH, SEB/SEH.
- A limited COP0 register bank with MFC0/MTC0/ERET, plus initial exception
  state for AdEL, AdES, RI, Ov, Syscall and Breakpoint. Cause.BD, EPC,
  BadVAddr, Status.EXL and BEV vector selection are covered by host tests.
- Bus callbacks for memory and optional synchronous syscall handling.
- A bounded PspMachine execution loop and PT_LOAD byte/BSS staging after
  the caller has parsed and relocated the image.

## Explicitly not implemented

- Full Allegrex ISA, VFPU, COP1 floating point, COP2/GE command execution,
  LL/SC atomic semantics, cache/prefetch instructions and complete CP0/MMU/TLB.
- PSP kernel boot, interrupt delivery, thread scheduling, module loading,
  import/NID dispatch in this interpreter, device MMIO and complete PSP HLE.
- PRX decryption, automatic extraction of a verified load base, or automatic
  conversion of this interpreter into ARM11 AOT code.
- A complete GE-to-PICA200 renderer or game-specific gameplay systems.

## Validation

tests/allegrex_core_test.cpp exercises representative integer operations,
delay slots, memory faults, exception state, unaligned merge semantics and
the selected MIPS32/Allegrex extensions. tests/psp_machine_test.cpp covers
loading a small program into the emulated PSP RAM and bounded execution.

These are instruction-level and synthetic-program tests. They do not establish
that every instruction emitted by the commercial Ben 10 executable is covered.
The next acceptance gate is to disassemble the legally extracted, decrypted
Ben 10 executable, inventory instruction frequencies, and compare every
encountered opcode against this core and PSPRecomp's translator before
attempting game execution.
