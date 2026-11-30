#include "allegrex_core.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>

using namespace ben10::allegrex;

struct Memory { std::array<std::uint8_t, 4096> bytes{}; };
static bool rd8(void *p, std::uint32_t a, std::uint8_t *v) { auto &m=*static_cast<Memory*>(p); if(a>=m.bytes.size()) return false; *v=m.bytes[a]; return true; }
static bool rd16(void *p, std::uint32_t a, std::uint16_t *v) { std::uint8_t x,y; if(!rd8(p,a,&x)||!rd8(p,a+1,&y)) return false; *v=static_cast<std::uint16_t>(x|(y<<8)); return true; }
static bool rd32(void *p, std::uint32_t a, std::uint32_t *v) { std::uint16_t x,y; if(!rd16(p,a,&x)||!rd16(p,a+2,&y)) return false; *v=static_cast<std::uint32_t>(x)|(static_cast<std::uint32_t>(y)<<16); return true; }
static bool wr8(void *p, std::uint32_t a, std::uint8_t v) { auto &m=*static_cast<Memory*>(p); if(a>=m.bytes.size()) return false; m.bytes[a]=v; return true; }
static bool wr16(void *p, std::uint32_t a, std::uint16_t v) { return wr8(p,a,static_cast<std::uint8_t>(v))&&wr8(p,a+1,static_cast<std::uint8_t>(v>>8)); }
static bool wr32(void *p, std::uint32_t a, std::uint32_t v) { return wr16(p,a,static_cast<std::uint16_t>(v))&&wr16(p,a+2,static_cast<std::uint16_t>(v>>16)); }
static std::uint32_t i(unsigned op,unsigned rs,unsigned rt,std::uint16_t imm) { return (op<<26)|(rs<<21)|(rt<<16)|imm; }
static void put(Memory &m,unsigned a,std::uint32_t v) { assert(wr32(&m,a,v)); }

int main() {
    Memory mem;
    Bus bus{&mem,rd8,rd16,rd32,wr8,wr16,wr32};
    Cpu cpu;
    reset(cpu,0);

    // ADDIU; SW/LW round trip; r0 remains immutable.
    put(mem,0,i(9,0,1,0x1234));
    put(mem,4,i(9,0,2,0x0100));
    put(mem,8,i(43,2,1,0));
    put(mem,12,i(35,2,3,0));
    assert(step(cpu,bus)==Fault::None && cpu.gpr[1]==0x1234);
    assert(step(cpu,bus)==Fault::None && cpu.gpr[2]==0x100);
    assert(step(cpu,bus)==Fault::None);
    assert(step(cpu,bus)==Fault::None && cpu.gpr[3]==0x1234);

    // Taken BEQ executes exactly one delay-slot instruction before redirect.
    reset(cpu,0x100);
    put(mem,0x100,i(4,0,0,2));       // target 0x10c
    put(mem,0x104,i(9,0,4,7));      // delay slot
    put(mem,0x108,i(9,0,5,99));     // skipped
    put(mem,0x10c,i(9,0,6,11));     // target
    assert(step(cpu,bus)==Fault::None && cpu.pc==0x104);
    assert(step(cpu,bus)==Fault::None && cpu.gpr[4]==7 && cpu.pc==0x10c);
    assert(step(cpu,bus)==Fault::None && cpu.gpr[6]==11 && cpu.gpr[5]==0);

    // Misaligned LW is surfaced, not silently read.
    reset(cpu,0x200);
    cpu.gpr[2]=0x101;
    put(mem,0x200,i(35,2,3,0));
    assert(step(cpu,bus)==Fault::MisalignedAccess);
    assert(cpu.fault_pc==0x200 && cpu.fault_instruction==i(35,2,3,0));

    // SYSCALL is a distinct host trap and preserves the encoded 20-bit code.
    reset(cpu,0x300);
    put(mem,0x300,(0x12345u << 6) | 0x0Cu);
    assert(step(cpu,bus)==Fault::Syscall);
    assert(cpu.trap_code==0x12345u && cpu.fault_pc==0x300);

    // A host syscall callback can handle the trap and resume execution.
    struct TrapState { unsigned calls=0; std::uint32_t code=0; };
    TrapState trap;
    Bus trap_bus=bus;
    trap_bus.user=&trap;
    trap_bus.read32=[](void *p,std::uint32_t a,std::uint32_t *v)->bool {
        auto *t=static_cast<TrapState*>(p); if(a!=0x300u) return false;
        *v=(0x54321u<<6)|0x0Cu; return true;
    };
    trap_bus.syscall=[](void *p,Cpu *c,std::uint32_t code)->bool {
        auto *t=static_cast<TrapState*>(p); ++t->calls; t->code=code;
        c->gpr[2]=0x8002013Au; return true;
    };
    reset(cpu,0x300);
    assert(step(cpu,trap_bus)==Fault::None);
    assert(trap.calls==1 && trap.code==0x54321u && cpu.gpr[2]==0x8002013Au);

    // COP0 register transfer subset: MTC0 Status, MFC0 Status.
    reset(cpu,0x380);
    cpu.gpr[5]=0x00000002u;
    put(mem,0x380,(16u<<26)|(4u<<21)|(5u<<16)|(12u<<11)); // mtc0 r5,Status
    put(mem,0x384,(16u<<26)|(0u<<21)|(6u<<16)|(12u<<11)); // mfc0 r6,Status
    assert(step(cpu,bus)==Fault::None && cpu.cp0[12]==2u);
    assert(step(cpu,bus)==Fault::None && cpu.gpr[6]==2u);

    // ERET restores EPC and clears Status.EXL.
    reset(cpu,0x388);
    cpu.cp0[14]=0x500u;
    cpu.cp0[12]=0x2u;
    put(mem,0x388,(16u<<26)|(16u<<21)|0x18u);
    assert(step(cpu,bus)==Fault::None);
    assert(cpu.pc==0x500u && (cpu.cp0[12] & 2u)==0u);

    // Precise exception state: syscall in a branch delay slot sets BD and EPC=branch.
    reset(cpu,0x600);
    put(mem,0x600,i(4,0,0,1)); // BEQ -> 0x608
    put(mem,0x604,(0x55u<<6)|0x0Cu); // SYSCALL in delay slot
    assert(step(cpu,bus)==Fault::None);
    assert(step(cpu,bus)==Fault::Syscall);
    assert((cpu.cp0[13] & 0x80000000u)!=0u);
    assert(((cpu.cp0[13] >> 2) & 31u)==8u);
    assert(cpu.cp0[14]==0x600u && cpu.pc==0x80000080u);
    assert((cpu.cp0[12] & 2u)!=0u);
    clear_fault(cpu);

    // Address error records BadVAddr and AdEL, with EPC at faulting instruction.
    reset(cpu,0x700);
    cpu.gpr[2]=0x101;
    put(mem,0x700,i(35,2,3,0));
    assert(step(cpu,bus)==Fault::MisalignedAccess);
    assert(cpu.cp0[8]==0x101u && cpu.cp0[14]==0x700u);
    assert(((cpu.cp0[13] >> 2) & 31u)==4u);

    // Misaligned stores must raise AdES (5), not AdEL (4), and capture BadVAddr.
    reset(cpu,0x740);
    cpu.gpr[2]=0x101u; cpu.gpr[3]=0xAABBCCDDu;
    put(mem,0x740,i(43,2,3,0));
    assert(step(cpu,bus)==Fault::MisalignedStore);
    assert(cpu.cp0[8]==0x101u && cpu.cp0[14]==0x740u);
    assert(((cpu.cp0[13] >> 2) & 31u)==5u);

    // BEV selects the bootstrap exception vector.
    reset(cpu,0x780);
    cpu.cp0[12]=(1u<<22);
    put(mem,0x780,(0x7Fu<<26)); // unsupported opcode
    assert(step(cpu,bus)==Fault::ReservedInstruction);
    assert(cpu.pc==0xBFC00180u);


    // Little-endian unaligned merge loads/stores used by MIPS code.
    assert(bus.write32(bus.user,0x900u,0x44332211u));
    reset(cpu,0x800); cpu.gpr[2]=0x900u; cpu.gpr[3]=0xAABBCCDDu;
    put(mem,0x800,i(34,2,3,0)); // LWL r3,0(r2)
    assert(step(cpu,bus)==Fault::None && cpu.gpr[3]==0x11BBCCDDu);
    reset(cpu,0x804); cpu.gpr[2]=0x900u; cpu.gpr[3]=0xAABBCCDDu;
    put(mem,0x804,i(38,2,3,1)); // LWR r3,1(r2)
    assert(step(cpu,bus)==Fault::None && cpu.gpr[3]==0xAA443322u);
    reset(cpu,0x808); cpu.gpr[2]=0x900u; cpu.gpr[3]=0xAABBCCDDu;
    put(mem,0x808,i(42,2,3,1)); // SWL r3,1(r2)
    assert(step(cpu,bus)==Fault::None);
    std::uint32_t merged=0;
    assert(bus.read32(bus.user,0x900u,&merged) && merged==0x4433AABBu);
    assert(bus.write32(bus.user,0x900u,0x44332211u));
    reset(cpu,0x80C); cpu.gpr[2]=0x900u; cpu.gpr[3]=0xAABBCCDDu;
    put(mem,0x80C,i(46,2,3,1)); // SWR r3,1(r2)
    assert(step(cpu,bus)==Fault::None);
    assert(bus.read32(bus.user,0x900u,&merged) && merged==0xBBCCDD11u);

    std::cout << "Allegrex phase-1 tests passed\\n";
    return 0;
}
