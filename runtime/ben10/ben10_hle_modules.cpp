#include "ben10_hle_modules.hpp"
#include "ben10_hle_services.hpp"
#ifdef PSP_HAVE_AVCODEC
#include "psp_avc_decoder.hpp"
#include "psp_atrac_hle.hpp"
#endif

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

#include <cstdio>
#include <utility>

namespace ben10 {
namespace {
void hle_checkpoint(const char *stage, const char *detail) {
    if (FILE *file = std::fopen("sdmc:/3ds/ben10/boot-report.txt", "a")) {
        std::fprintf(file, "stage=%s\ndetail=%s\n", stage, detail);
        std::fclose(file);
    }
}
}

void register_psp_hle_modules(psprecomp::Runtime &runtime, p3p3ds::KernelState &kernel,
    PoeGePipelineTriangleFn ge_triangle_sink, void *ge_triangle_user,
    PspGeHleStateCallback ge_state_callback, void *ge_state_user,
    p3p3ds::ge::WorkerHooks ge_worker_hooks, bool (*native_ready)(void *),
    bool (*native_preflight)(void *, const p3p3ds::ge::GeRegisters &)) {
    kernel.system_params().timezone_minutes = 0;
    hle_checkpoint("hle-timezone-ready", "System parameter defaults configured.");
    hle_checkpoint("hle-threadman-hook-starting", "Installing ThreadMan post-import hook.");
    p3p3ds::hle::install_threadman_post_import_hook();
    hle_checkpoint("hle-threadman-hook-complete", "ThreadMan post-import hook installed.");

    hle_checkpoint("hle-sysmem-starting", "Registering SysMemUserForUser.");
    p3p3ds::hle::register_sysmem_user_for_user(runtime, kernel);
    hle_checkpoint("hle-sysmem-complete", "SysMemUserForUser registered.");

    hle_checkpoint("hle-threadman-starting", "Registering ThreadManForUser.");
    p3p3ds::hle::register_threadman_for_user(runtime, kernel);
    hle_checkpoint("hle-threadman-complete", "ThreadManForUser registered.");

    hle_checkpoint("hle-display-starting", "Registering sceDisplay.");
    p3p3ds::hle::register_display_module(runtime, kernel);
    hle_checkpoint("hle-display-complete", "sceDisplay registered.");

    hle_checkpoint("hle-ge-starting", "Registering sceGe_user.");
    p3p3ds::hle::register_ge_module(runtime, kernel);
    hle_checkpoint("hle-ge-complete", "sceGe_user registered.");

    hle_checkpoint("hle-umd-starting", "Registering sceUmdUser.");
    p3p3ds::hle::register_umd_module(runtime, kernel);
    hle_checkpoint("hle-umd-complete", "sceUmdUser registered.");

    hle_checkpoint("hle-audio-starting", "Registering sceAudio.");
    p3p3ds::hle::register_audio_module(runtime, kernel);
    hle_checkpoint("hle-audio-complete", "sceAudio registered.");

    hle_checkpoint("hle-iofilemgr-starting", "Registering IoFileMgrForUser.");
    p3p3ds::hle::register_iofilemgr_module(runtime, kernel);
    hle_checkpoint("hle-iofilemgr-complete", "IoFileMgrForUser registered.");

    hle_checkpoint("hle-modulemgr-starting", "Registering ModuleMgrForUser.");
    p3p3ds::hle::register_modulemgr_module(runtime, kernel);
    hle_checkpoint("hle-modulemgr-complete", "ModuleMgrForUser registered.");

    hle_checkpoint("hle-sascore-starting", "Registering sceSasCore.");
    p3p3ds::hle::register_sascore_module(runtime, kernel);
    hle_checkpoint("hle-sascore-complete", "sceSasCore registered.");

    hle_checkpoint("hle-mpeg-starting", "Registering sceMpeg.");
    p3p3ds::hle::register_mpeg_module(runtime, kernel);
#ifdef PSP_HAVE_AVCODEC
    register_psp_atrac_hle(runtime);
    if (!install_psp_avc_decoder(kernel))
        hle_checkpoint("avc-decoder-unavailable", "Could not initialize libavcodec; retaining timing-only MPEG backend.");
    else hle_checkpoint("avc-decoder-ready", "Native H264 decoding enabled.");
#endif
    hle_checkpoint("hle-mpeg-complete", "sceMpeg registered.");

    hle_checkpoint("hle-utility-starting", "Registering sceUtility.");
    p3p3ds::hle::register_utility_module(runtime, kernel);
    hle_checkpoint("hle-utility-complete", "sceUtility registered.");

    hle_checkpoint("hle-utils-starting", "Registering UtilsForUser.");
    p3p3ds::hle::register_utils_module(runtime, kernel);
    hle_checkpoint("hle-utils-complete", "UtilsForUser registered.");

    hle_checkpoint("hle-ctrl-starting", "Registering sceCtrl.");
    p3p3ds::hle::register_ctrl_module(runtime, kernel);
    hle_checkpoint("hle-ctrl-complete", "sceCtrl registered.");

    hle_checkpoint("hle-extra-services-starting", "Registering additional PSP HLE services.");
    register_extra_psp_hle_services(runtime, kernel);
    hle_checkpoint("hle-extra-services-complete", "Additional PSP HLE services registered.");

    if (ge_triangle_sink) {
        hle_checkpoint("hle-ge-renderer-starting", "Installing GE-to-PICA200 renderer callbacks.");
        install_psp_ge_hle_renderer(kernel, ge_triangle_sink, ge_triangle_user,
                                    ge_state_callback, ge_state_user, std::move(ge_worker_hooks), native_ready, native_preflight);
        hle_checkpoint("hle-ge-renderer-complete", "GE-to-PICA200 renderer callbacks installed.");
    }
}
} // namespace ben10

