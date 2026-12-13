#pragma once
#include "poe_ge_pipeline.h"
#include "p3p3ds/ge/renderer.hpp"
#include "p3p3ds/ge/async_renderer.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "psp_ge_hle_types.hpp"
#include <cstdint>
#include <memory>
#include <vector>
namespace psprecomp { class GuestMemory; }
namespace p3p3ds::ge { struct GeRegisters; }
namespace ben10 {
struct GeV5Stats { std::uint64_t shared_draws{}, shared_vertices{}, rejected_draws{}, shadow_us{}, native_us{}, native_skipped{}; };
// Call only after GE drain (or before guest execution).
GeV5Stats ge_v5_stats();
void decode_psp_ge_hle_state(const p3p3ds::ge::GeRegisters &registers, PoeGeState &state);
// Installs a renderer into KernelState::ge(). sceGeListEnQueue/Sync then
// drive this renderer through the existing P3P3DS GE queue and HLE imports.
void install_psp_ge_hle_renderer(p3p3ds::KernelState &kernel,
    PoeGePipelineTriangleFn triangle_sink, void *triangle_user,
    PspGeHleStateCallback state_callback = nullptr, void *state_user = nullptr,
    p3p3ds::ge::WorkerHooks worker_hooks = {}, bool (*native_ready)(void *) = nullptr,
    bool (*native_preflight)(void *, const p3p3ds::ge::GeRegisters &) = nullptr);
}
