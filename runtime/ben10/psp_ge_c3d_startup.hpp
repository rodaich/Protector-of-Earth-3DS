#pragma once
#include "ben10_hle_modules.hpp"
#include "poe_ge_citro3d.h"
#include "psp_ge_hle_types.hpp"
namespace ben10 {
struct PspGeC3DStartupContext {
    PoeGeC3DRenderer *renderer{};
    std::uint16_t target_width{400}, target_height{240};
    int depth_test{1};
};
void psp_ge_c3d_hle_state_callback(void *user, psprecomp::GuestMemory &memory,
    const p3p3ds::ge::GeRegisters &registers, const PoeGeState &state,
    const PspGeHleTextureView &texture);
// Call after C3D_Init and poe_ge_c3d_init, during game-runtime HLE startup.
// This installs poe_ge_c3d_emit_triangle into KernelState::ge() and binds the
// guest texture/state snapshot immediately before each primitive is submitted.
inline void register_psp_hle_modules_citro3d(psprecomp::Runtime &runtime,
    p3p3ds::KernelState &kernel, PspGeC3DStartupContext &context) {
    register_psp_hle_modules(runtime,kernel,&poe_ge_c3d_emit_triangle,
        context.renderer,&psp_ge_c3d_hle_state_callback,&context);
}
}
