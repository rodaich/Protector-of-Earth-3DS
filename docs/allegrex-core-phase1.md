# Allegrex core — phase 1

This change adds a standalone, bus-driven integer interpreter foundation for
Ben 10 PSP2CTR. It is deliberately separate from the 3DS demo harness and does
not claim to boot the game.

Implemented in this phase:
- 32 GPRs with hard-wired r0, HI/LO and instruction counter.
- MIPS-I integer arithmetic, shifts, comparisons, multiply/divide.
- Conditional branches, jumps/calls and one real delay slot.
- Aligned byte/halfword/word memory operations through caller-provided bus callbacks.
- Sticky, inspectable fault state with PC and instruction word.

Not implemented:
- Allegrex VFPU, COP0/COP1/COP2/GE commands, PSP syscalls/traps, LL/SC,
  unaligned merge loads/stores (LWL/LWR/SWL/SWR), cache operations, exceptions
  and interrupt delivery.
- PSP virtual memory mapping, PRX bootstrap, HLE dispatch, scheduler, audio or
  GE-to-PICA200 presentation.

The interpreter is not yet wired to the pinned PSPRecomp runner or the 3DS
application. Before connecting it, validate the exact Ben 10 BOOT.BIN load
address, entry point, relocation results and memory map. Do not execute an
encrypted or unverified image.
