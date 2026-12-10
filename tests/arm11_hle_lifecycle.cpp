// Synthetic PSP HLE lifecycle regression on ARM11, no game data.
#include <3ds.h>
#include <cstdio>
#include <memory>
#include <sys/stat.h>
#include "ben10_hle_services.hpp"
#include "psprecomp/runtime.hpp"
#include "p3p3ds/kernel_state.hpp"

static const char *report_path = "sdmc:/3ds/hle-lifecycle/report.txt";
static void mark(const char *s) {
    if (auto *file = std::fopen(report_path, "a")) {
        std::fprintf(file, "%s\n", s);
        std::fclose(file);
    }
}
static bool run_test() {
    auto runtime = std::make_unique<psprecomp::Runtime>();
    auto kernel = std::make_unique<p3p3ds::KernelState>();
    mark("runtime-allocated");
    kernel->threads().init_root_thread("hle-lifecycle", 0x08000500u, 0x09FFF000u, 0u);
    ben10::register_extra_psp_hle_services(*runtime, *kernel);
    mark("imports-registered");
    auto call = [&](const char *module, std::uint32_t nid, std::uint32_t a0, std::uint32_t a1 = 0u) {
        psprecomp::AllegrexContext ctx{};
        ctx.gpr[4] = a0; ctx.gpr[5] = a1;
        runtime->invoke_import(module, nid, ctx);
        return ctx.gpr[2];
    };
    if (call("sceCtrl", 0x6A2774F3u, 13333u) != 0u) return false;
    if (call("sceCtrl", 0x6A2774F3u, 6000u) != 13333u) return false;
    mark("sampling-cycle-pass");
    const auto uid = kernel->threads().create_callback("synthetic", 0x08000120u, 0u);
    if (uid <= 0 || call("scePower", 0x04B7766Eu, 0xffffffffu, uid) != 0u) return false;
    if (call("scePower", 0x04B7766Eu, 0xffffffffu, uid) != 1u) return false;
    mark("callback-allocation-pass");
    psprecomp::AllegrexContext intr{};
    intr.gpr[4] = 30u; intr.gpr[5] = 0u;
    intr.gpr[6] = 0x08000600u; intr.gpr[7] = 0x08000700u;
    runtime->memory().store32(intr.gpr[6], 0x03e00008u);
    runtime->invoke_import("InterruptManager", 0xCA04A2B9u, intr);
    if (intr.gpr[2] != 0u) return false;
    if (call("InterruptManager", 0xFB8E22ECu, 30u) != 0u) return false;
    ben10::register_extra_psp_hle_services(*runtime, *kernel);
    if (call("sceCtrl", 0x6A2774F3u, 0u) != 0u) return false;
    if (call("scePower", 0x04B7766Eu, 0xffffffffu, uid) != 0u) return false;
    if (call("InterruptManager", 0xFB8E22ECu, 30u) != 0x8002013Au) return false;
    mark("restart-state-pass");
    return !runtime->stopped();
}
int main() {
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, nullptr);
    mkdir("sdmc:/3ds",0777);
    mkdir("sdmc:/3ds/hle-lifecycle",0777);
    std::remove(report_path);
    mark("startup");
    bool ok = false;
    try { ok = run_test(); } catch (...) { mark("exception"); }
    mark(ok ? "all-pass" : "failed");
    std::puts(ok ? "ARM11 HLE lifecycle passed" : "ARM11 HLE lifecycle failed");
    while (aptMainLoop()) { hidScanInput(); if (hidKeysDown() & KEY_START) break; gspWaitForVBlank(); }
    gfxExit();
    return ok ? 0 : 1;
}
