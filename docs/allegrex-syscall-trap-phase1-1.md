# Allegrex syscall trap interface — phase 1.1

This increment adds a host-dispatch boundary for the MIPS `SYSCALL` instruction.
It is a narrow runtime primitive, not a PSP syscall implementation by itself.

## Contract

- The 20-bit syscall code is decoded from instruction bits 25..6.
- If `Bus::syscall` is installed, it receives the opaque bus user pointer,
  the live CPU context, and the decoded code.
- Returning `true` means the host handled the call synchronously. The
  interpreter continues after the syscall instruction and the callback may
  update GPRs (normally v0/v1) and other CPU state.
- Returning `false`, or omitting the callback, reports `Fault::Syscall`.
  The fault record preserves the instruction PC and word; `Cpu::trap_code`
  preserves the decoded code.
- `BREAK` is reported separately as `Fault::Breakpoint`.

## Why this is not yet PSP HLE

PSP imports are normally reached through the PRX import/stub mechanism and
resolved by module + NID, while CPU `SYSCALL` traps are a distinct path.
The callback is only the seam where a future PSP kernel dispatcher can be
connected. It does not guess NIDs, return fake success values, or install
unverified game-specific behaviour.

## Remaining integration gates

1. Validate the extracted, decrypted ULUS10307 BOOT.BIN and its relocation
   map; do not execute an image whose encryption state is unknown.
2. Build a PSP address-space adapter for code, data, BSS, scratchpad and
   memory-mapped regions, with explicit bounds and permission checks.
3. Connect the validated PRX entry point to a scheduler/CPU execution loop.
4. Implement syscall dispatch and exception delivery against the PSP ABI.
5. Add Allegrex COP0 and VFPU semantics based on verified instruction
   encodings, with instruction-level tests.
6. Reconcile PSPRecomp's generated block ABI with the interpreter state before
   mixing AOT blocks and interpreted instructions.
7. Validate HLE module/NID coverage per title; reusable P3P3DS services are
   candidates, not proof of Ben 10 compatibility.
8. Complete GE state/texture/CLUT/rasterization translation and Citro3D
   submission, then connect the real renderer to the upper-screen target.

The existing 3DS harness remains the known-good hardware smoke test. This
change does not connect the Allegrex core to the harness, load BOOT.BIN on
hardware, or produce a playable game/CIA.
