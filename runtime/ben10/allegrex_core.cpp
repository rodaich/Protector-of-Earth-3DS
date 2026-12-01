#include "allegrex_core.hpp"

#include <cstdint>
#include <limits>

namespace ben10::allegrex {
namespace {
constexpr std::uint32_t mask16 = 0xFFFFu;
std::int32_t sx16(std::uint32_t v) { return static_cast<std::int16_t>(v & mask16); }

std::uint32_t exception_code(Fault f) {
    switch (f) {
    case Fault::Fetch: case Fault::MisalignedAccess: return 4u; // AdEL
    case Fault::Load: return 4u;                                // AdEL
    case Fault::Store: case Fault::MisalignedStore: return 5u;                               // AdES
    case Fault::ReservedInstruction: return 10u;                // RI
    case Fault::ArithmeticOverflow: return 12u;                 // Ov
    case Fault::Syscall: return 8u;                              // Sys
    case Fault::Breakpoint: return 9u;                           // BP
    default: return 0u;
    }
}
Fault fail(Cpu &c, Fault f, std::uint32_t pc, std::uint32_t ins,
           std::uint32_t badvaddr = 0u, bool has_badvaddr = false) {
    c.fault = f; c.fault_pc = pc; c.fault_instruction = ins;
    const std::uint32_t old_cause = c.cp0[13];
    c.cp0[13] = (old_cause & 0x00000300u) |
                (exception_code(f) << 2) |
                (c.in_delay_slot ? 0x80000000u : 0u);
    c.cp0[14] = c.in_delay_slot ? pc - 4u : pc; // EPC points to branch on BD.
    if (has_badvaddr) c.cp0[8] = badvaddr;
    c.cp0[12] |= (1u << 1); // Status.EXL
    const bool bev = (c.cp0[12] & (1u << 22)) != 0u;
    c.pc = bev ? 0xBFC00180u : 0x80000080u;
    c.delay_pending = false;
    return f;
}
bool read32(const Bus &b, std::uint32_t a, std::uint32_t &v) {
    return b.read32 && (a & 3u) == 0u && b.read32(b.user, a, &v);
}
bool read16(const Bus &b, std::uint32_t a, std::uint16_t &v) {
    return b.read16 && (a & 1u) == 0u && b.read16(b.user, a, &v);
}
bool write32(const Bus &b, std::uint32_t a, std::uint32_t v) {
    return b.write32 && (a & 3u) == 0u && b.write32(b.user, a, v);
}
bool write16(const Bus &b, std::uint32_t a, std::uint16_t v) {
    return b.write16 && (a & 1u) == 0u && b.write16(b.user, a, v);
}
bool overflow_add(std::int32_t a, std::int32_t b, std::int32_t &out) {
    const std::int64_t x = static_cast<std::int64_t>(a) + b;
    if (x < std::numeric_limits<std::int32_t>::min() || x > std::numeric_limits<std::int32_t>::max()) return true;
    out = static_cast<std::int32_t>(x); return false;
}
bool overflow_sub(std::int32_t a, std::int32_t b, std::int32_t &out) {
    const std::int64_t x = static_cast<std::int64_t>(a) - b;
    if (x < std::numeric_limits<std::int32_t>::min() || x > std::numeric_limits<std::int32_t>::max()) return true;
    out = static_cast<std::int32_t>(x); return false;
}
}

void reset(Cpu &cpu, std::uint32_t entry_pc) {
    cpu = Cpu{}; cpu.pc = entry_pc;
}

void clear_fault(Cpu &cpu) {
    cpu.fault = Fault::None;
    cpu.fault_pc = 0;
    cpu.fault_instruction = 0;
    cpu.in_delay_slot = false;
}

Fault step(Cpu &c, const Bus &b) {
    if (c.fault != Fault::None) return c.fault;
    const std::uint32_t pc = c.pc;
    const bool was_delay = c.delay_pending;
    c.in_delay_slot = was_delay;
    std::uint32_t ins = 0;
    if (!read32(b, pc, ins)) return fail(c, (pc & 3u) ? Fault::MisalignedAccess : Fault::Fetch, pc, 0, pc, true);

    const std::uint32_t delayed_target = c.pending_target;
    c.delay_pending = false;
    c.pc = pc + 4u;
    const unsigned op = ins >> 26, rs = (ins >> 21) & 31u, rt = (ins >> 16) & 31u;
    const unsigned rd = (ins >> 11) & 31u, sh = (ins >> 6) & 31u, fn = ins & 63u;
    const std::uint32_t a = c.gpr[rs], v = c.gpr[rt], imm = ins & mask16;
    const std::int32_t simm = sx16(imm);
    std::uint32_t result = 0, address = 0;
    bool write_rt = false, write_rd = false, branch = false;
    std::uint32_t target = 0;
    auto branch_to = [&](bool take) {
        if (!take) return Fault::None;
        if (was_delay) return Fault::BranchInDelaySlot;
        branch = true; target = c.pc + (static_cast<std::uint32_t>(simm) << 2); return Fault::None;
    };
    auto load_fault = [&](std::uint32_t addr) { return fail(c, Fault::Load, pc, ins, addr, true); };
    auto store_fault = [&](std::uint32_t addr) { return fail(c, Fault::Store, pc, ins, addr, true); };

    switch (op) {
    case 0: // SPECIAL
        switch (fn) {
        case 0x00: result = v << sh; write_rd = true; break; // SLL
        case 0x02:
            if (rs == 1u) { // ROTR
                const unsigned n = sh & 31u;
                result = (v >> n) | (v << ((32u - n) & 31u));
            } else {
                result = v >> sh; // SRL
            }
            write_rd = true; break;
        case 0x03: result = static_cast<std::uint32_t>(static_cast<std::int32_t>(v) >> sh); write_rd = true; break;
        case 0x04: result = v << (a & 31u); write_rd = true; break;
        case 0x06:
            if (sh == 1u) { // ROTRV
                const unsigned n = a & 31u;
                result = (v >> n) | (v << ((32u - n) & 31u));
            } else {
                result = v >> (a & 31u); // SRLV
            }
            write_rd = true; break;
        case 0x07: result = static_cast<std::uint32_t>(static_cast<std::int32_t>(v) >> (a & 31u)); write_rd = true; break;
        case 0x0A: if (v == 0u) { result = a; write_rd = true; } break; // MOVZ
        case 0x0B: if (v != 0u) { result = a; write_rd = true; } break; // MOVN
        case 0x08: if (was_delay) return fail(c, Fault::BranchInDelaySlot, pc, ins); branch = true; target = a; break; // JR
        case 0x09: if (was_delay) return fail(c, Fault::BranchInDelaySlot, pc, ins); if (rd) c.gpr[rd] = pc + 8u; branch = true; target = a; break;
        case 0x0C: { // SYSCALL: delegate to PSP trap/HLE dispatcher
            const std::uint32_t code = (ins >> 6) & 0xFFFFFu;
            c.trap_code = code;
            if (b.syscall && b.syscall(b.syscall_user ? b.syscall_user : b.user, &c, code)) break;
            return fail(c, Fault::Syscall, pc, ins);
        }
        case 0x0D: return fail(c, Fault::Breakpoint, pc, ins); // BREAK
        case 0x10: result = c.hi; write_rd = true; break;
        case 0x11: c.hi = a; break;
        case 0x12: result = c.lo; write_rd = true; break;
        case 0x13: c.lo = a; break;
        case 0x18: { const std::int64_t p = static_cast<std::int64_t>(static_cast<std::int32_t>(a)) * static_cast<std::int32_t>(v); c.lo = static_cast<std::uint32_t>(p); c.hi = static_cast<std::uint32_t>(static_cast<std::uint64_t>(p) >> 32); break; }
        case 0x19: { const std::uint64_t p = static_cast<std::uint64_t>(a) * v; c.lo = static_cast<std::uint32_t>(p); c.hi = static_cast<std::uint32_t>(p >> 32); break; }
        case 0x1A: if (v) {
            const std::int32_t lhs = static_cast<std::int32_t>(a), rhs = static_cast<std::int32_t>(v);
            if (lhs == std::numeric_limits<std::int32_t>::min() && rhs == -1) { c.lo = a; c.hi = 0; }
            else { c.lo = static_cast<std::uint32_t>(lhs / rhs); c.hi = static_cast<std::uint32_t>(lhs % rhs); }
        } break;
        case 0x1B: if (v) { c.lo = a / v; c.hi = a % v; } break;
        case 0x20: { std::int32_t x; if (overflow_add(static_cast<std::int32_t>(a), static_cast<std::int32_t>(v), x)) return fail(c, Fault::ArithmeticOverflow, pc, ins); result = static_cast<std::uint32_t>(x); write_rd = true; break; }
        case 0x21: result = a + v; write_rd = true; break;
        case 0x22: { std::int32_t x; if (overflow_sub(static_cast<std::int32_t>(a), static_cast<std::int32_t>(v), x)) return fail(c, Fault::ArithmeticOverflow, pc, ins); result = static_cast<std::uint32_t>(x); write_rd = true; break; }
        case 0x23: result = a - v; write_rd = true; break;
        case 0x24: result = a & v; write_rd = true; break;
        case 0x25: result = a | v; write_rd = true; break;
        case 0x26: result = a ^ v; write_rd = true; break;
        case 0x27: result = ~(a | v); write_rd = true; break;
        case 0x2A: result = static_cast<std::int32_t>(a) < static_cast<std::int32_t>(v); write_rd = true; break;
        case 0x2B: result = a < v; write_rd = true; break;
        default: return fail(c, Fault::ReservedInstruction, pc, ins);
        }
        break;
    case 28: { // SPECIAL2: common MIPS32/Allegrex integer extensions
        const std::uint64_t accumulator =
            (static_cast<std::uint64_t>(c.hi) << 32) | c.lo;
        switch (fn) {
        case 0x00: { // MADD
            const std::int64_t product =
                static_cast<std::int64_t>(static_cast<std::int32_t>(a)) *
                static_cast<std::int64_t>(static_cast<std::int32_t>(v));
            const std::uint64_t sum = accumulator + static_cast<std::uint64_t>(product);
            c.lo = static_cast<std::uint32_t>(sum);
            c.hi = static_cast<std::uint32_t>(sum >> 32);
            break;
        }
        case 0x01: { // MADDU
            const std::uint64_t sum = accumulator +
                static_cast<std::uint64_t>(a) * static_cast<std::uint64_t>(v);
            c.lo = static_cast<std::uint32_t>(sum);
            c.hi = static_cast<std::uint32_t>(sum >> 32);
            break;
        }
        case 0x02: { // MUL, low 32 bits are identical for signed/unsigned products
            result = static_cast<std::uint32_t>(
                static_cast<std::uint64_t>(a) * static_cast<std::uint64_t>(v));
            write_rd = true;
            break;
        }
        case 0x04: { // MSUB
            const std::int64_t product =
                static_cast<std::int64_t>(static_cast<std::int32_t>(a)) *
                static_cast<std::int64_t>(static_cast<std::int32_t>(v));
            const std::uint64_t difference = accumulator - static_cast<std::uint64_t>(product);
            c.lo = static_cast<std::uint32_t>(difference);
            c.hi = static_cast<std::uint32_t>(difference >> 32);
            break;
        }
        case 0x05: { // MSUBU
            const std::uint64_t difference = accumulator -
                static_cast<std::uint64_t>(a) * static_cast<std::uint64_t>(v);
            c.lo = static_cast<std::uint32_t>(difference);
            c.hi = static_cast<std::uint32_t>(difference >> 32);
            break;
        }
        case 0x20: // CLZ
        case 0x21: { // CLO
            const std::uint32_t value = fn == 0x20 ? ~a : a;
            unsigned count = 0;
            for (std::uint32_t bit = 0x80000000u; bit && (value & bit); bit >>= 1)
                ++count;
            result = count;
            write_rd = true;
            break;
        }
        default: return fail(c, Fault::ReservedInstruction, pc, ins);
        }
        break;
    }
    case 31: { // SPECIAL3: EXT, INS and byte-shuffle/sign-extend operations
        if (fn == 0x00u) { // EXT rt, rs, pos, size-1
            const unsigned size = rd + 1u;
            if (sh + size > 32u)
                return fail(c, Fault::ReservedInstruction, pc, ins);
            const std::uint32_t mask = size == 32u ? 0xFFFFFFFFu : ((1u << size) - 1u);
            result = (a >> sh) & mask;
            write_rt = true;
        } else if (fn == 0x04u) { // INS rt, rs, msb, lsb
            if (rd < sh)
                return fail(c, Fault::ReservedInstruction, pc, ins);
            const unsigned size = rd - sh + 1u;
            const std::uint32_t low_mask = size == 32u ? 0xFFFFFFFFu : ((1u << size) - 1u);
            const std::uint32_t mask = low_mask << sh;
            result = (v & ~mask) | ((a << sh) & mask);
            write_rt = true;
        } else if (fn == 0x20u) { // BSHFL: WSBH/SEB/SEH selected by shamt
            if (sh == 0x03u) { // WSBH
                result = ((v & 0x00FF00FFu) << 8) | ((v & 0xFF00FF00u) >> 8);
            } else if (sh == 0x11u) { // SEB
                result = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(v)));
            } else if (sh == 0x19u) { // SEH
                result = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(v)));
            } else {
                return fail(c, Fault::ReservedInstruction, pc, ins);
            }
            write_rd = true;
        } else {
            return fail(c, Fault::ReservedInstruction, pc, ins);
        }
        break;
    }
    case 16: { // COP0: MFC0, MTC0 and ERET subset
        const unsigned cop_rs = rs;
        if (cop_rs == 0u) { // MFC0 rt, rd
            if (rt != 0u) c.gpr[rt] = c.cp0[rd];
        } else if (cop_rs == 4u) { // MTC0 rd, rt
            c.cp0[rd] = v;
        } else if (cop_rs == 16u && fn == 0x18u) { // ERET
            // ERET is privileged; the current core has no guest privilege model.
            // Restore EPC and clear Status.EXL (bit 1).
            c.pc = c.cp0[14];
            c.cp0[12] &= ~(1u << 1);
            c.delay_pending = false;
            c.gpr[0] = 0;
            c.fault = Fault::None; c.in_delay_slot = false;
            ++c.instructions;
            return Fault::None;
        } else {
            return fail(c, Fault::ReservedInstruction, pc, ins);
        }
        break;
    }
    case 1: { // REGIMM
        bool take;
        bool link = false;
        switch (rt) {
        case 0: take = static_cast<std::int32_t>(a) < 0; break; // BLTZ
        case 1: take = static_cast<std::int32_t>(a) >= 0; break; // BGEZ
        case 16: take = static_cast<std::int32_t>(a) < 0; link = true; break; // BLTZAL
        case 17: take = static_cast<std::int32_t>(a) >= 0; link = true; break; // BGEZAL
        default: return fail(c, Fault::ReservedInstruction, pc, ins);
        }
        // MIPS specifies the link write for BLTZAL/BGEZAL even when not taken.
        if (link) c.gpr[31] = pc + 8u;
        Fault f = branch_to(take); if (f != Fault::None) return fail(c, f, pc, ins); break;
    }
    case 2: case 3: // J / JAL
        if (was_delay) return fail(c, Fault::BranchInDelaySlot, pc, ins);
        if (op == 3) c.gpr[31] = pc + 8u;
        branch = true; target = ((pc + 4u) & 0xF0000000u) | ((ins & 0x03FFFFFFu) << 2); break;
    case 4: { Fault f = branch_to(a == v); if (f != Fault::None) return fail(c, f, pc, ins); break; }
    case 5: { Fault f = branch_to(a != v); if (f != Fault::None) return fail(c, f, pc, ins); break; }
    case 6: { Fault f = branch_to(static_cast<std::int32_t>(a) <= 0); if (f != Fault::None) return fail(c, f, pc, ins); break; }
    case 7: { Fault f = branch_to(static_cast<std::int32_t>(a) > 0); if (f != Fault::None) return fail(c, f, pc, ins); break; }
    case 8: { std::int32_t x; if (overflow_add(static_cast<std::int32_t>(a), simm, x)) return fail(c, Fault::ArithmeticOverflow, pc, ins); result = static_cast<std::uint32_t>(x); write_rt = true; break; }
    case 9: result = a + static_cast<std::uint32_t>(simm); write_rt = true; break;
    case 10: result = static_cast<std::int32_t>(a) < simm; write_rt = true; break;
    case 11: result = a < static_cast<std::uint32_t>(simm); write_rt = true; break;
    case 12: result = a & imm; write_rt = true; break;
    case 13: result = a | imm; write_rt = true; break;
    case 14: result = a ^ imm; write_rt = true; break;
    case 15: result = imm << 16; write_rt = true; break;
    case 32: case 36: // LB / LBU
        address = a + static_cast<std::uint32_t>(simm);
        { std::uint8_t x = 0; if (!b.read8 || !b.read8(b.user, address, &x)) return load_fault(address); result = x; }
        if (op == 32) result = static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int8_t>(result)));
        write_rt = true; break;
    case 33: case 37: { // LH / LHU
        address = a + static_cast<std::uint32_t>(simm); std::uint16_t x;
        if (!read16(b, address, x)) return fail(c, (address & 1u) ? Fault::MisalignedAccess : Fault::Load, pc, ins, address, true);
        result = op == 33 ? static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(x))) : x; write_rt = true; break;
    }
    case 34: case 38: { // LWL / LWR (little-endian merge loads)
        address = a + static_cast<std::uint32_t>(simm);
        const std::uint32_t aligned = address & ~3u;
        std::uint32_t word = 0;
        if (!read32(b, aligned, word)) return load_fault(address);
        const unsigned offset = address & 3u;
        if (op == 34) {
            const unsigned shift = (3u - offset) * 8u;
            const std::uint32_t preserve = 0x00FFFFFFu >> (offset * 8u);
            result = (c.gpr[rt] & preserve) | (word << shift);
        } else {
            static constexpr std::uint32_t preserve_masks[4] = {
                0x00000000u, 0xFF000000u, 0xFFFF0000u, 0xFFFFFF00u
            };
            result = (c.gpr[rt] & preserve_masks[offset]) |
                     (word >> (offset * 8u));
        }
        write_rt = true;
        break;
    }
    case 35: address = a + static_cast<std::uint32_t>(simm); if (!read32(b, address, result)) return fail(c, (address & 3u) ? Fault::MisalignedAccess : Fault::Load, pc, ins, address, true); write_rt = true; break;
    case 40: address = a + static_cast<std::uint32_t>(simm); if (!b.write8 || !b.write8(b.user, address, static_cast<std::uint8_t>(v))) return store_fault(address); break;
    case 42: case 46: { // SWL / SWR (little-endian merge stores)
        address = a + static_cast<std::uint32_t>(simm);
        const std::uint32_t aligned = address & ~3u;
        std::uint32_t old_word = 0;
        if (!read32(b, aligned, old_word)) return store_fault(address);
        const unsigned offset = address & 3u;
        std::uint32_t mask = 0, data = 0;
        if (op == 42) {
            const unsigned shift = (3u - offset) * 8u;
            mask = 0xFFFFFFFFu >> shift;
            data = v >> shift;
        } else {
            const unsigned shift = offset * 8u;
            mask = 0xFFFFFFFFu << shift;
            data = v << shift;
        }
        const std::uint32_t merged = (old_word & ~mask) | (data & mask);
        if (!write32(b, aligned, merged)) return store_fault(address);
        break;
    }
    case 41: address = a + static_cast<std::uint32_t>(simm); if (!write16(b, address, static_cast<std::uint16_t>(v))) return fail(c, (address & 1u) ? Fault::MisalignedStore : Fault::Store, pc, ins, address, true); break;
    case 43: address = a + static_cast<std::uint32_t>(simm); if (!write32(b, address, v)) return fail(c, (address & 3u) ? Fault::MisalignedStore : Fault::Store, pc, ins, address, true); break;
    default: return fail(c, Fault::ReservedInstruction, pc, ins);
    }

    if (write_rd && rd) c.gpr[rd] = result;
    if (write_rt && rt) c.gpr[rt] = result;
    if (branch) { c.delay_pending = true; c.pending_target = target; }
    else if (was_delay) c.pc = delayed_target;
    c.gpr[0] = 0;
    ++c.instructions;
    return Fault::None;
}

} // namespace ben10::allegrex
