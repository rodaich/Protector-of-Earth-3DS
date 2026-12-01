#pragma once

#include <cstdint>

namespace ben10::allegrex {

enum class Fault : std::uint8_t {
    None, Fetch, Load, Store, ReservedInstruction, ArithmeticOverflow,
    MisalignedAccess, MisalignedStore, BranchInDelaySlot, Syscall, Breakpoint
};

struct Cpu;

struct Bus {
    void *user = nullptr;
    bool (*read8)(void *, std::uint32_t, std::uint8_t *) = nullptr;
    bool (*read16)(void *, std::uint32_t, std::uint16_t *) = nullptr;
    bool (*read32)(void *, std::uint32_t, std::uint32_t *) = nullptr;
    bool (*write8)(void *, std::uint32_t, std::uint8_t) = nullptr;
    bool (*write16)(void *, std::uint32_t, std::uint16_t) = nullptr;
    bool (*write32)(void *, std::uint32_t, std::uint32_t) = nullptr;
    // Return true when the host handled the PSP syscall and updated CPU state.
    bool (*syscall)(void *, Cpu *, std::uint32_t) = nullptr;
    // Optional independent context for the syscall dispatcher. Kept last to
    // preserve existing aggregate initializers for the memory callbacks.
    void *syscall_user = nullptr;
};

struct Cpu {
    std::uint32_t gpr[32]{};
    // Minimal architectural COP0 register bank. Only explicitly implemented
    // registers/instructions are readable/writable; this is not a full PSP MMU.
    std::uint32_t cp0[32]{};
    std::uint32_t hi = 0, lo = 0, pc = 0;
    std::uint32_t pending_target = 0;
    bool delay_pending = false;
    std::uint64_t instructions = 0;
    Fault fault = Fault::None;
    std::uint32_t fault_pc = 0;
    std::uint32_t fault_instruction = 0;
    std::uint32_t trap_code = 0;
    bool in_delay_slot = false;
};

// Executes one instruction from the implemented MIPS-I/MIPS32 integer subset.
// Includes selected Allegrex operations (ROTR/ROTRV, SPECIAL2 and SPECIAL3).
// SYSCALL/BREAK are surfaced as traps; a Bus::syscall callback may handle a
// syscall synchronously. Branches use a real delay slot. Unsupported VFPU,
// COP1/COP2, LL/SC and other unimplemented operations return ReservedInstruction.
Fault step(Cpu &cpu, const Bus &bus);
void reset(Cpu &cpu, std::uint32_t entry_pc);
// Clears the interpreter stop flag after the host has inspected/handled a trap.
// CP0 Cause/EPC/BadVAddr and the exception vector are preserved.
void clear_fault(Cpu &cpu);

} // namespace ben10::allegrex
