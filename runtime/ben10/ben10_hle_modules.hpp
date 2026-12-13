#pragma once
#include "psp_ge_hle_renderer.hpp"

namespace psprecomp { class Runtime; }
namespace p3p3ds { class KernelState; }

namespace ben10 {

// Registers only the reusable, game-independent PSP HLE modules from the
// pinned P3P3DS MIT submodule. P3P-specific one-off NID overrides are excluded.
// Every matching NID still requires per-title ABI/behaviour validation.
void register_psp_hle_modules(psprecomp::Runtime &runtime, p3p3ds::KernelState &kernel,
    PoeGePipelineTriangleFn ge_triangle_sink = nullptr, void *ge_triangle_user = nullptr,
    PspGeHleStateCallback ge_state_callback = nullptr, void *ge_state_user = nullptr,
    p3p3ds::ge::WorkerHooks ge_worker_hooks = {}, bool (*native_ready)(void *) = nullptr,
    bool (*native_preflight)(void *, const p3p3ds::ge::GeRegisters &) = nullptr);

} // namespace ben10

