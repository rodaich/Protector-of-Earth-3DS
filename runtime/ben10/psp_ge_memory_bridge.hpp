#pragma once
#include "psp_memory.hpp"
extern "C" {
#include "../../3ds-test/source/poe_ge_pipeline.h"
}
namespace ben10::allegrex {
/* Adapter passed to PoeGeMemoryReadFn. Reads RAM, VRAM and scratchpad through
 * the same address normalization/range checks used by Allegrex load/store.
 */
inline int psp_ge_read_memory(void *user, std::uint32_t address,
                              void *destination, std::size_t size) {
    auto *memory = static_cast<PspMemory *>(user);
    if (!memory || (!destination && size != 0) ||
        !memory->contains(address, size))
        return 0;
    auto *out = static_cast<std::uint8_t *>(destination);
    for (std::size_t i = 0; i < size; ++i) {
        if (!memory->read8(address + static_cast<std::uint32_t>(i), out[i]))
            return 0;
    }
    return 1;
}
inline PoeGeMemoryReadFn psp_ge_memory_reader() {
    return &psp_ge_read_memory;
}
} // namespace ben10::allegrex
