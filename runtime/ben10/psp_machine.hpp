#pragma once

#include "psp_memory.hpp"

#include <cstddef>
#include <cstdint>

namespace ben10::allegrex {

// Minimal execution container joining the portable CPU core and PSP memory.
// ELF/PRX parsing and relocation stay in the host-side loader; callers pass
// already-relocated PT_LOAD bytes and their runtime addresses here.
class PspMachine {
public:
    PspMachine();
    PspMemory &memory() { return memory_; }
    const PspMemory &memory() const { return memory_; }
    Cpu &cpu() { return cpu_; }
    const Cpu &cpu() const { return cpu_; }
    Bus &bus() { return bus_; }

    bool load_segment(std::uint32_t address, const std::uint8_t *file_data,
                      std::size_t file_size, std::size_t memory_size);
    bool start(std::uint32_t entry_address);
    Fault step();
    // Executes at most max_instructions. Returns None on a trap-free budget
    // exhaustion; inspect cpu().instructions to distinguish it from exit.
    Fault run(std::size_t max_instructions);

private:
    PspMemory memory_;
    Cpu cpu_{};
    Bus bus_{};
};

} // namespace ben10::allegrex
