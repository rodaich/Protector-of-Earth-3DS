#pragma once
#include "poe_ge_pipeline.h"
#include "p3p3ds/ge/renderer.hpp"
#include "p3p3ds/kernel_state.hpp"
#include <cstdint>\n#include <memory>
#include <vector>
namespace psprecomp { class GuestMemory; }
namespace p3p3ds::ge { struct GeRegisters; }
namespace ben10 {
struct PspGeHleTextureView {
    const std::uint8_t *rgba{};
    std::size_t size{};
    std::uint16_t width{}, height{};
    std::uint64_t hash{};
    bool valid{};
};
using PspGeHleStateCallback = void (*)(void *user, psprecomp::GuestMemory &memory,
                                      const p3p3ds::ge::GeRegisters &registers,
                                      const PoeGeState &state,
                                      const PspGeHleTextureView &texture);
void decode_psp_ge_hle_state(const p3p3ds::ge::GeRegisters &registers, PoeGeState &state);
// Installs a renderer into KernelState::ge(). sceGeListEnQueue/Sync then
// drive this renderer through the existing P3P3DS GE queue and HLE imports.
void install_psp_ge_hle_renderer(p3p3ds::KernelState &kernel,
    PoeGePipelineTriangleFn triangle_sink, void *triangle_user,
    PspGeHleStateCallback state_callback = nullptr, void *state_user = nullptr);
}
