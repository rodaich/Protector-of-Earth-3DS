#pragma once
#include "p3p3ds/kernel_state.hpp"
#include "psprecomp/elf32.hpp"
#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace ben10 {
struct GuestMemoryLayout {
    std::uint32_t heap_begin{}, heap_end{}, stack_begin{}, stack_end{};
};

// PSP-1000 user RAM ends at 0x0A000000. Keep the existing 64 KiB root
// stack and a bounded 1 MiB thread-stack arena disjoint from allocations.
// Use relocated PT_LOAD memory sizes (including BSS), never file sizes.
inline GuestMemoryLayout configure_guest_memory(p3p3ds::KernelState &kernel,
    const psprecomp::Elf32Image &elf, std::uint32_t load_base, bool shared_stack=false) {
    constexpr std::uint64_t ram_begin=0x08800000u, stack_end=0x09FF0000u;
    const std::uint64_t stack_begin=shared_stack?stack_end:stack_end-0x00100000u;
    std::uint64_t image_end=ram_begin;
    bool loaded=false;
    const auto &segments=elf.segments();
    for (std::size_t i=0;i<segments.size();++i) {
        const auto &segment=segments[i];
        if (segment.type!=1u || !segment.memory_size) continue;
        const auto address=static_cast<std::uint64_t>(elf.segment_runtime_address(i,load_base));
        const auto end=address+segment.memory_size;
        if (address<ram_begin || end>stack_begin)
            throw std::runtime_error("ELF PT_LOAD intersects reserved PSP memory");
        image_end=std::max(image_end,end);
        loaded=true;
    }
    if (!loaded) throw std::runtime_error("ELF has no loadable user memory");
    const auto heap_begin=(image_end+0xFFFu)&~std::uint64_t{0xFFFu};
    if (heap_begin>=stack_begin) throw std::runtime_error("No user heap after ELF load");
    const GuestMemoryLayout layout{static_cast<std::uint32_t>(heap_begin),
        static_cast<std::uint32_t>(stack_begin),static_cast<std::uint32_t>(stack_begin),
        static_cast<std::uint32_t>(stack_end)};
    kernel.sysmem()=p3p3ds::hle::SysMemManager(layout.heap_begin,layout.heap_end);
    kernel.threads().set_stack_floor(shared_stack?layout.heap_begin:layout.stack_begin);
    if(!kernel.threads().set_shared_stack_sysmem(shared_stack?&kernel.sysmem():nullptr))
        throw std::runtime_error("Guest stack policy must be configured before thread creation");
    return layout;
}
} // namespace ben10
