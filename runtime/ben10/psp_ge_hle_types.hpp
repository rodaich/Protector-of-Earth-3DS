#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>
#include "poe_ge_state.h"
namespace psprecomp { class GuestMemory; }
namespace p3p3ds::ge { struct GeRegisters; }
namespace ben10 {
struct PspGeHleTextureView {
    const std::uint8_t *rgba{};
    std::size_t size{};
    std::uint16_t width{}, height{};
    std::uint64_t hash{};
    bool valid{};
    bool cache_hit{}; // decoded RGBA reused from the bounded working set
    // Optional immutable owner: consumers may retain this beyond the callback.
    std::shared_ptr<const std::vector<std::uint8_t>> owner{};
    bool native_unavailable{}; // textured PSP draw could not be represented by the bounded native cache
};
using PspGeHleStateCallback = void (*)(void *user, psprecomp::GuestMemory &memory,
    const p3p3ds::ge::GeRegisters &registers, const PoeGeState &state,
    const PspGeHleTextureView &texture);
}
