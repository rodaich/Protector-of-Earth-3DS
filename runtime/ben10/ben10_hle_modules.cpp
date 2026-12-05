#include "ben10_hle_modules.hpp"
#include "ben10_hle_services.hpp"

#include "p3p3ds/hle/audio.hpp"
#include "p3p3ds/hle/display.hpp"
#include "p3p3ds/hle/ge.hpp"
#include "p3p3ds/hle/hle_modules.hpp"
#include "p3p3ds/hle/iofilemgr.hpp"
#include "p3p3ds/hle/mpeg.hpp"
#include "p3p3ds/hle/sascore.hpp"
#include "p3p3ds/hle/sysmem.hpp"
#include "p3p3ds/hle/threadman.hpp"
#include "p3p3ds/hle/umd.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "psprecomp/runtime.hpp"

namespace ben10 {

void register_psp_hle_modules(psprecomp::Runtime &runtime, p3p3ds::KernelState &kernel,
    PoeGePipelineTriangleFn ge_triangle_sink, void *ge_triangle_user,
    PspGeHleStateCallback ge_state_callback, void *ge_state_user,
    p3p3ds::ge::WorkerHooks ge_worker_hooks) {
    // Ben 10 starts with a neutral UTC system-time setting; games may override it.
    kernel.system_params().timezone_minutes = 0;
    // This is the reusable module set from P3P3DS, intentionally without
    // register_all_hle_modules(): that aggregator also installs title-specific
    // "first frame" overrides for Persona 3 Portable.
    p3p3ds::hle::install_threadman_post_import_hook();
    p3p3ds::hle::register_sysmem_user_for_user(runtime, kernel);
    p3p3ds::hle::register_threadman_for_user(runtime, kernel);
    p3p3ds::hle::register_display_module(runtime, kernel);
    p3p3ds::hle::register_ge_module(runtime, kernel);
    p3p3ds::hle::register_umd_module(runtime, kernel);
    p3p3ds::hle::register_audio_module(runtime, kernel);
    p3p3ds::hle::register_iofilemgr_module(runtime, kernel);
    // The reusable loader is needed for PSP PRX modules imported at runtime.
    // Do not install the Persona 3-specific aggregator or its one-off NID overrides.
    p3p3ds::hle::register_modulemgr_module(runtime, kernel);
    p3p3ds::hle::register_sascore_module(runtime, kernel);
    p3p3ds::hle::register_mpeg_module(runtime, kernel);
    p3p3ds::hle::register_utility_module(runtime, kernel);
    p3p3ds::hle::register_utils_module(runtime, kernel);
    p3p3ds::hle::register_ctrl_module(runtime, kernel);
    register_extra_psp_hle_services(runtime, kernel);
    if (ge_triangle_sink)
        install_psp_ge_hle_renderer(kernel, ge_triangle_sink, ge_triangle_user,
                                    ge_state_callback, ge_state_user, std::move(ge_worker_hooks));
}

} // namespace ben10
