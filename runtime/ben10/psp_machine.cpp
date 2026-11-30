#include "psp_machine.hpp"

namespace ben10::allegrex {

PspMachine::PspMachine() : bus_(PspMemory::make_bus(memory_)) {}

bool PspMachine::load_segment(std::uint32_t address,
                              const std::uint8_t *file_data,
                              std::size_t file_size,
                              std::size_t memory_size) {
    if (file_size > memory_size || (file_size != 0 && file_data == nullptr))
        return false;
    if (!memory_.contains(address, memory_size))
        return false;
    if (file_size && !memory_.write_block(address, file_data, file_size))
        return false;
    const std::uint64_t bss_address =
        static_cast<std::uint64_t>(address) + file_size;
    if (memory_size > file_size) {
        if (bss_address > 0xFFFFFFFFull ||
            !memory_.zero(static_cast<std::uint32_t>(bss_address),
                          memory_size - file_size))
            return false;
    }
    return true;
}

bool PspMachine::start(std::uint32_t entry_address) {
    if ((entry_address & 3u) != 0u || !memory_.contains(entry_address, 4))
        return false;
    reset(cpu_, entry_address);
    return true;
}

Fault PspMachine::step() {
    return allegrex::step(cpu_, bus_);
}

Fault PspMachine::run(std::size_t max_instructions) {
    for (std::size_t i = 0; i < max_instructions; ++i) {
        const Fault result = step();
        if (result != Fault::None)
            return result;
    }
    return Fault::None;
}

} // namespace ben10::allegrex
