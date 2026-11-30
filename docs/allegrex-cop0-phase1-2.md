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
