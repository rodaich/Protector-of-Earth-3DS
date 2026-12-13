#pragma once
#include <cstdint>
namespace ben10::v21 {
// PSP syscall integer arguments use the EABI a0..a7 register window (r4..r11).
template<class Registers> constexpr std::uint32_t atrac_remain_address(const Registers &gpr) {
    return gpr[8];
}
template<class Memory> bool valid_word_output(Memory &mem, std::uint32_t addr) {
    return addr==0 || ((addr & 3u)==0 && mem.contains(addr,4));
}
// Preserve early diagnostics and exponentially spaced repeats, not a console
// redraw per guest printf. The counts remain visible in periodic boot reports.
struct GuestLogBudget {
    std::uint64_t calls{}, displayed{}, suppressed{};
    bool allow() {
        ++calls;
        const bool show=calls<=8 || (calls>=16 && (calls&(calls-1))==0);
        if(show) ++displayed; else ++suppressed;
        return show;
    }
};
}
