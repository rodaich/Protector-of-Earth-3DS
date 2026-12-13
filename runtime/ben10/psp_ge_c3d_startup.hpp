#pragma once
#include "psp_ge_c3d_context.hpp"
namespace psprecomp { class Runtime; }
namespace p3p3ds { class KernelState; }
namespace ben10 {
void register_psp_hle_modules(psprecomp::Runtime &runtime,p3p3ds::KernelState &kernel,
    PoeGePipelineTriangleFn triangle_sink,void *triangle_user,
    PspGeHleStateCallback state_callback,void *state_user,
    p3p3ds::ge::WorkerHooks ge_worker_hooks = {}, bool (*native_ready)(void *) = nullptr,
    bool (*native_preflight)(void *, const p3p3ds::ge::GeRegisters &) = nullptr);
// Call after C3D_Init and poe_ge_c3d_init, during game-runtime HLE startup.
// Installs poe_ge_c3d_emit_triangle and automatic guest texture/state binding.
void psp_ge_c3d_triangle_sink(void *user,const PoeGePipelineVertex *a,const PoeGePipelineVertex *b,const PoeGePipelineVertex *c);
inline bool register_psp_hle_modules_citro3d(psprecomp::Runtime &runtime,
    p3p3ds::KernelState &kernel,PspGeC3DStartupContext &context) {
    if(!context.renderer || !context.renderer->initialized)return false;
    register_psp_hle_modules(runtime,kernel,&psp_ge_c3d_triangle_sink,
        &context,&psp_ge_c3d_hle_state_callback,&context,
        context.ge_worker_hooks
#ifdef PSP_GE_V20
        , [](void *user) {
            auto &c=*static_cast<PspGeC3DStartupContext *>(user);
            if(c.software_scanout_pending)return false;
#ifdef PSP_V25_SYNC
            return c.v25_sync.admit_native();
#else
            return true;
#endif
        }
#if defined(PSP_GE_V28) && defined(PSP_V25_SYNC)
        , &psp_ge_c3d_preflight
#endif
#endif
        );
    return true;
}
}

