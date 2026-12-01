#pragma once
#include "ben10_hle_modules.hpp"
#include "psp_ge_c3d_context.hpp"
namespace ben10 {
// Call after C3D_Init and poe_ge_c3d_init, during game-runtime HLE startup.
// Installs poe_ge_c3d_emit_triangle in KernelState::ge() and binds the guest
// texture/state snapshot immediately before each primitive is submitted.
inline bool register_psp_hle_modules_citro3d(psprecomp::Runtime &runtime,
    p3p3ds::KernelState &kernel, PspGeC3DStartupContext &context) {
    if(!context.renderer || !context.renderer->initialized) return false;
    register_psp_hle_modules(runtime,kernel,&poe_ge_c3d_emit_triangle,
        context.renderer,&psp_ge_c3d_hle_state_callback,&context);
    return true;
}
}
