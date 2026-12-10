#pragma once
#include "psp_scanout.h"
#include <cstring>
#include "p3p3ds/hle/display.hpp"

namespace psp_scanout_bridge {
enum class Result { presented, disabled, invalid };
/* Link the generic HLE display descriptor to a bounded guest-memory reader.
 * Caller runs at the presentation boundary and must fence guest GPU writes.
 * Invalid requests leave the previous output unchanged. */
template<class Memory>
Result render(Memory &memory, const p3p3ds::hle::DisplayFramebufInfo &info,
              std::uint8_t *destination, std::size_t capacity) {
    constexpr std::size_t output_size = 400u*240*3;
    if (!destination || capacity<output_size) return Result::invalid;
    if (!info.active || !info.topaddr) {
        std::memset(destination,0,output_size);
        return Result::disabled;
    }
    if (info.mode != 0 || info.width != 480 || info.height != 272 ||
        info.bufferwidth<480 || info.bufferwidth>2048 || info.bufferwidth%64 ||
        info.pixelformat<0 || info.pixelformat>3 || (info.topaddr&15u))
        return Result::invalid;
    const std::size_t bytes=static_cast<std::size_t>(info.bufferwidth)*272*
        (info.pixelformat==3?4u:2u);
    if (!memory.contains(info.topaddr,bytes)) return Result::invalid;
    const auto *src=memory.raw_pointer(info.topaddr,bytes);
    if (!src || !psp_scanout(src,bytes,info.bufferwidth,info.pixelformat,
                            destination,capacity)) return Result::invalid;
    return Result::presented;
}
}
