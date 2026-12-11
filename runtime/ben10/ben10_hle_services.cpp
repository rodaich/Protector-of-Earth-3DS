#include "ben10_hle_services.hpp"

#include "p3p3ds/kernel_state.hpp"
#include "psprecomp/runtime.hpp"
#include "psprecomp/common.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <deque>
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

namespace ben10 {
namespace {

constexpr std::uint32_t kSuccess = 0u;
constexpr std::uint32_t kIllegalAddress = 0x80000103u;
constexpr std::uint32_t kKernelIllegalAddress = 0x800200D3u;
// PSP SceRtcTick is measured in microseconds since 0001-01-01.
// The shared P3P3DS virtual clock starts at 2008-01-01 UTC.
constexpr std::uint64_t kPspEpochOffsetUs = 62135596800000000ull;
constexpr std::int64_t kVirtualEpochUnixSeconds = 1199145600ll;

struct SubInterrupt {
    std::uint32_t handler{0};
    std::uint32_t argument{0};
    bool enabled{false};
    bool registered{false};
};
constexpr std::uint32_t kInterruptCount = 67u;
constexpr std::uint32_t kSubInterruptCount = 16u;
constexpr std::uint32_t kVblankInterrupt = 30u;
using SubInterruptTable =
    std::array<std::array<SubInterrupt, kSubInterruptCount>, kInterruptCount>;
// Lifetime is owned by the HLE handlers of one Runtime. No process-global
// state survives a guest restart or leaks between simultaneously active guests.
// Volatile RAM is a fixed PSP system region, not a user-heap allocation.
constexpr std::uint32_t kVolatileBase = 0x08400000u;
constexpr std::uint32_t kVolatileSize = 0x00400000u;
constexpr std::uint32_t kInvalidMode = 0x80000107u;
constexpr std::uint32_t kVolatileInUse = 0x802B0200u;
constexpr std::uint32_t kSemaOverflow = 0x800201AEu;
constexpr std::uint32_t kCannotWait = 0x800201A7u;
// Local extension of the reusable scheduler's host-wait range.
constexpr auto kVolatileWait = static_cast<p3p3ds::hle::WaitType>(0x105u);
struct VolatileWaiter {
    std::int32_t uid{};
    std::uint32_t ticket{}, address_out{}, size_out{};
};
struct ExtraHleState {
    SubInterruptTable sub_interrupts{};
    std::uint64_t display_boundary{};
    bool pending_clock_vblank{};
    std::uint64_t ge_pixels{}, ge_vertices{}, ge_prims{};
    std::uint32_t impose_language_mode{1u};
    std::uint32_t impose_button_mode{1u};
    std::array<bool, 0x700> utility_modules_loaded{};
    std::int32_t registered_exit_callback{-1};
    std::array<std::int32_t, 16> power_callback_slots{};
    std::uint32_t ctrl_sampling_cycle{0u};
    bool volatile_locked{};
    std::uint32_t volatile_ticket{};
    std::deque<VolatileWaiter> volatile_waiters;
    std::vector<std::int32_t> umd_waiters;
    ExtraHleState() { power_callback_slots.fill(-1); }
};

// Fixed mounted-disc model. Hot swapping is deliberately not simulated here.
std::uint32_t umd_drive_state(const p3p3ds::KernelState &kernel) {
    const auto &umd = kernel.umd();
    return !umd.medium_present() ? 0x01u : umd.activation_requested() ? 0x32u : 0x12u;
}
constexpr std::uint32_t kUmdWaitMask = 0x3Bu; // disc absent/present, not-ready/ready/readable
constexpr std::uint32_t kUmdInvalidArgument = 0x80010016u;
constexpr std::int32_t kUmdWaitCancel = static_cast<std::int32_t>(0x800201A9u);
bool utility_module_known(std::uint32_t module) {
    // Keep the existing virtual module-ID catalogue consistent for load/unload.
    return (module >= 0x0100u && module <= 0x0108u) ||
           (module >= 0x0200u && module <= 0x0203u) ||
           (module >= 0x0300u && module <= 0x0308u) ||
           (module >= 0x0400u && module <= 0x0402u) ||
           module == 0x0500u || module == 0x0600u ||
           module == 0x03FEu || module == 0x03FFu;
}

// PSPRecomp supports one active runtime per process; this hook follows that
// same ownership, and registration resets it for every boot.
std::weak_ptr<ExtraHleState> clock_state;
p3p3ds::KernelState *clock_kernel{};

struct PendingSubInterrupt {
    std::uint32_t subintr{};
    std::uint32_t handler{};
    std::uint32_t argument{};
};

void dispatch_vblank_callbacks(
    psprecomp::Runtime &runtime, p3p3ds::KernelState &kernel,
    psprecomp::AllegrexContext &ctx,
    const std::shared_ptr<std::vector<PendingSubInterrupt>> &pending,
    std::size_t index, std::function<void(psprecomp::Runtime &, psprecomp::AllegrexContext &)> done) {
    if (index >= pending->size()) {
        done(runtime, ctx);
        return;
    }
    const auto item = (*pending)[index];
    const bool previous_interrupt_state = kernel.interrupts_enabled();
    kernel.set_interrupts_enabled(false);
    runtime.event("subintr_vblank_dispatch", {
        {"intr", kVblankInterrupt}, {"subintr", item.subintr},
        {"handler", item.handler}, {"argument", item.argument}});
    const auto resume = ctx;
    kernel.threads().call_guest(runtime, ctx, resume, item.handler,
        {item.subintr, item.argument}, ctx.gpr[28],
        [&kernel, pending, index, done = std::move(done), previous_interrupt_state](
            psprecomp::Runtime &rt, psprecomp::AllegrexContext &callback_ctx, std::uint32_t result) mutable {
            kernel.set_interrupts_enabled(previous_interrupt_state);
            rt.event("subintr_vblank_return", {
                {"intr", kVblankInterrupt}, {"subintr", (*pending)[index].subintr},
                {"result", result}});
            dispatch_vblank_callbacks(rt, kernel, callback_ctx, pending, index + 1u, std::move(done));
        });
}

// A display refresh is a clock event, not something a PSP title must
// explicitly request through WaitVblank. Keep existing wait semantics while
// delivering clock boundaries during rendering/polling loops as well.
void clocked_post_import(psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
    if (!clock_kernel) return;
    auto state=clock_state.lock();
    if (!state) return;
    auto &kernel=*clock_kernel;
    auto &tm=kernel.threads();
    tm.on_syscall_return(rt,ctx);
    if (rt.stopped()) return;
    const auto boundary=tm.vblank_count();
    if (boundary>state->display_boundary) {
        state->display_boundary=boundary;
        kernel.display().advance_vblank();
        state->pending_clock_vblank=true;
    }
    if (!state->pending_clock_vblank || !kernel.interrupts_enabled()) return;
    // The import may have switched PSP threads or launched another guest
    // callback: defer interrupt delivery until an ordinary return boundary.
    if (!psprecomp::runtime_thread_switch_generation_matches(psprecomp::runtime_import_entry_generation())
        || ctx.pc!=psprecomp::runtime_dispatch_pc()) return;
    state->pending_clock_vblank=false;
    auto pending=std::make_shared<std::vector<PendingSubInterrupt>>();
    const auto &entries=state->sub_interrupts[kVblankInterrupt];
    for (std::uint32_t sub=0; sub<kSubInterruptCount; ++sub) {
        const auto &entry=entries[sub];
        if (entry.registered && entry.enabled)
            pending->push_back({sub,entry.handler,entry.argument});
    }
    if (pending->empty()) return;
    ctx.pc=ctx.gpr[31]; // save the continuation after this completed import
    dispatch_vblank_callbacks(rt,kernel,ctx,pending,0u,[](auto &,auto &){});
}

void register_vblank_wait(psprecomp::Runtime &runtime, p3p3ds::KernelState &kernel,
                          std::uint32_t nid, bool callbacks,
                          const std::shared_ptr<ExtraHleState> &state) {
    runtime.register_hle("sceDisplay", nid,
        [&kernel, callbacks, state](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            auto &tm = kernel.threads();
            state->display_boundary=std::max(state->display_boundary,tm.vblank_count()+1u);
            state->pending_clock_vblank=false;
            kernel.display().advance_vblank();
            auto pending = std::make_shared<std::vector<PendingSubInterrupt>>();
            if (kernel.interrupts_enabled()) {
                const auto &entries = state->sub_interrupts[kVblankInterrupt];
                for (std::uint32_t sub = 0; sub < kSubInterruptCount; ++sub) {
                    const auto &entry = entries[sub];
                    if (entry.registered && entry.enabled)
                        pending->push_back({sub, entry.handler, entry.argument});
                }
            }
            const auto finish_wait = [&kernel, callbacks](psprecomp::Runtime &finish_rt,
                psprecomp::AllegrexContext &finish_ctx) {
                auto &finish_tm = kernel.threads();
                finish_tm.block_current(finish_rt, finish_ctx,
                    p3p3ds::hle::WaitInfo{p3p3ds::hle::WaitType::Vblank, 0,
                        finish_tm.next_vblank_time(), 0u, callbacks});
            };
            dispatch_vblank_callbacks(rt, kernel, ctx, pending, 0u, finish_wait);
        });
}

template <typename Memory>
void store_u16(Memory &memory, std::uint32_t address, std::uint16_t value) {
    memory.store8(address, static_cast<std::uint8_t>(value & 0xFFu));
    memory.store8(address + 1u, static_cast<std::uint8_t>((value >> 8) & 0xFFu));
}

template <typename Memory>
void store_u64(Memory &memory, std::uint32_t address, std::uint64_t value) {
    memory.store32(address, static_cast<std::uint32_t>(value & 0xFFFFFFFFu));
    memory.store32(address + 4u, static_cast<std::uint32_t>(value >> 32));
}

} // namespace

void register_extra_psp_hle_services(psprecomp::Runtime &runtime, p3p3ds::KernelState &kernel) {
    // InterruptManager entries are retained per KernelState and dispatched
    // from the PSP display wait path at the VBlank boundary.
    constexpr std::uint32_t kUnknownSubInterrupt = 0x8002013Au; // SCE_KERNEL_ERROR_NOTFOUND
    const auto state = std::make_shared<ExtraHleState>();
    clock_state=state;
    clock_kernel=&kernel;
    psprecomp::set_runtime_post_import_hook(&clocked_post_import);

    // Override the reusable display waits so registered PSP VBlank subinterrupt
    // handlers execute as guest callbacks before the waiting thread is resumed.
    register_vblank_wait(runtime, kernel, 0x984C27E7u, false, state); // WaitVblankStart
    register_vblank_wait(runtime, kernel, 0x46F186C3u, true, state);  // WaitVblankStartCB
    register_vblank_wait(runtime, kernel, 0x36CDFADEu, false, state); // WaitVblank
    register_vblank_wait(runtime, kernel, 0x8EB9EC49u, true, state);  // WaitVblankCB
    runtime.register_hle("sceDisplay", 0x77ED8B3Au, // WaitVblankStartMultiCB
        [&kernel, state](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto count = static_cast<std::int32_t>(ctx.gpr[4]);
            if (count <= 0) { ctx.set_gpr(2, 0x800001FEu); return; }
            auto &tm = kernel.threads();
            state->display_boundary=std::max(state->display_boundary,tm.vblank_count()+static_cast<std::uint64_t>(count));
            state->pending_clock_vblank=false;
            auto pending = std::make_shared<std::vector<PendingSubInterrupt>>();
            for (std::int32_t frame = 0; frame < count; ++frame) {
                kernel.display().advance_vblank();
                if (!kernel.interrupts_enabled()) continue;
                const auto &entries = state->sub_interrupts[kVblankInterrupt];
                for (std::uint32_t sub = 0; sub < kSubInterruptCount; ++sub) {
                    const auto &entry = entries[sub];
                    if (entry.registered && entry.enabled)
                        pending->push_back({sub, entry.handler, entry.argument});
                }
            }
            const auto deadline = (tm.vblank_count() + static_cast<std::uint64_t>(count)) *
                p3p3ds::hle::ThreadManager::kVblankPeriodUs;
            const auto finish_wait = [&kernel, deadline](psprecomp::Runtime &finish_rt,
                psprecomp::AllegrexContext &finish_ctx) {
                kernel.threads().block_current(finish_rt, finish_ctx,
                    p3p3ds::hle::WaitInfo{p3p3ds::hle::WaitType::Vblank, 0, deadline, 0u, true});
            };
            dispatch_vblank_callbacks(rt, kernel, ctx, pending, 0u, finish_wait);
        });

    // A software GE may finish before the guest reaches DrawSync, but the
    // real PSP has an asynchronous GPU and a mode-0 synchronization can
    // yield the calling thread. Charge a bounded virtual GE duration based
    // on completed raster/vertex work, not wall-clock host speed.
    for (const bool all : {false,true}) {
        runtime.register_hle("sceGe_user", all ? 0xB287BD61u : 0x03444EB4u,
            [&kernel,state,all](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
                const auto mode=static_cast<std::int32_t>(ctx.gpr[all?4:5]);
                const auto result=kernel.ge().sync(rt,all?0:static_cast<std::int32_t>(ctx.gpr[4]),mode,all);
                ctx.set_gpr(2,static_cast<std::uint32_t>(result));
                if (rt.stopped() || mode!=0 || result!=0) return;
                const auto &stats=kernel.ge().renderer().stats();
                const auto delta=[](std::uint64_t now,std::uint64_t before) { return now>=before ? now-before : now; };
                const auto pixels=delta(stats.pixels,state->ge_pixels);
                const auto vertices=delta(stats.vertices,state->ge_vertices);
                const auto prims=delta(stats.prims,state->ge_prims);
                state->ge_pixels=stats.pixels; state->ge_vertices=stats.vertices; state->ge_prims=stats.prims;
                if (!kernel.interrupts_enabled() || (!pixels && !vertices && !prims)) return;
                // Conservative estimate: GE nominally runs at up to 166 MHz.
                // Bound per-sync timing to avoid malformed lists causing
                // multi-second guest stalls; polling mode remains nonblocking.
                const auto micros=std::min<std::uint64_t>(16683u,
                    1u + pixels/166u + vertices/16u + prims*2u);
                kernel.threads().delay_current(rt,ctx,static_cast<std::uint32_t>(micros),false);
            });
    }

    runtime.register_hle("InterruptManager", 0xCA04A2B9u,
        [state](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto intr = ctx.gpr[4];
            const auto sub = ctx.gpr[5];
            const auto handler = ctx.gpr[6];
            const auto argument = ctx.gpr[7];
            if (intr >= kInterruptCount || sub >= kSubInterruptCount || handler == 0u ||
                (handler & 3u) != 0u) {
                ctx.set_gpr(2, 0x800200D2u);
                return;
            }
            if (!rt.memory().contains(handler, 4u)) {
                ctx.set_gpr(2, kKernelIllegalAddress);
                return;
            }
            auto &entry = state->sub_interrupts[intr][sub];
            if (entry.registered) {
                ctx.set_gpr(2, 0x800200D2u); // duplicate registration: illegal state/argument
                rt.event("subintr_register_duplicate", {{"intr", intr}, {"subintr", sub}});
                return;
            }
            entry.handler = handler;
            entry.argument = argument;
            entry.enabled = false;
            entry.registered = true;
            ctx.set_gpr(2, kSuccess);
            rt.event("subintr_registered", {
                {"intr", intr}, {"subintr", sub}, {"handler", handler}, {"argument", argument}});
        });

    runtime.register_hle("InterruptManager", 0xD61E6961u,
        [state](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto intr = ctx.gpr[4];
            const auto sub = ctx.gpr[5];
            if (intr >= kInterruptCount || sub >= kSubInterruptCount) {
                ctx.set_gpr(2, 0x800200D2u);
                return;
            }
            auto &entry = state->sub_interrupts[intr][sub];
            if (!entry.registered) {
                ctx.set_gpr(2, kUnknownSubInterrupt);
                return;
            }
            entry = SubInterrupt{};
            ctx.set_gpr(2, kSuccess);
            rt.event("subintr_released", {{"intr", intr}, {"subintr", sub}});
        });

    runtime.register_hle("InterruptManager", 0xFB8E22ECu,
        [state](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto intr = ctx.gpr[4];
            const auto sub = ctx.gpr[5];
            if (intr >= kInterruptCount || sub >= kSubInterruptCount) {
                ctx.set_gpr(2, 0x800200D2u);
                return;
            }
            auto &entry = state->sub_interrupts[intr][sub];
            if (!entry.registered) {
                ctx.set_gpr(2, kUnknownSubInterrupt);
                return;
            }
            entry.enabled = true;
            ctx.set_gpr(2, kSuccess);
            rt.event("subintr_enabled", {{"intr", intr}, {"subintr", sub},
                {"handler", entry.handler}, {"argument", entry.argument}});
        });
    // sceKernelDisableSubIntr: disable a registered sub-interrupt without
    // discarding its callback/argument, allowing a later re-enable.
    runtime.register_hle("InterruptManager", 0x8A389411u,
        [state](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto intr = ctx.gpr[4];
            const auto sub = ctx.gpr[5];
            if (intr >= kInterruptCount || sub >= kSubInterruptCount) {
                ctx.set_gpr(2, 0x800200D2u);
                return;
            }
            auto &entry = state->sub_interrupts[intr][sub];
            if (!entry.registered) {
                ctx.set_gpr(2, kUnknownSubInterrupt);
                return;
            }
            entry.enabled = false;
            ctx.set_gpr(2, kSuccess);
            rt.event("subintr_disabled", {{"intr", intr}, {"subintr", sub}});
        });

    // SysMemUserForUser::sceKernelTotalFreeMemSize.
    runtime.register_hle("SysMemUserForUser", 0xF919F628u,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            ctx.set_gpr(2, kernel.sysmem().total_free_memory(2u));
        });

    // SysMemUserForUser::sceKernelSetCompiledSdkVersion.
    runtime.register_hle("SysMemUserForUser", 0x7591C7DBu,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            kernel.set_compiled_sdk_version(ctx.gpr[4]);
            ctx.set_gpr(2, kSuccess);
        });

    // Kernel_Library interrupt state. ResumeIntr is void on the PSP ABI.
    runtime.register_hle("Kernel_Library", 0x092968F4u,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            const auto previous = kernel.interrupts_enabled() ? 1u : 0u;
            kernel.set_interrupts_enabled(false);
            ctx.set_gpr(2, previous);
        });
    runtime.register_hle("Kernel_Library", 0x5F10D406u,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            kernel.set_interrupts_enabled(ctx.gpr[4] != 0u);
        });

    // sceImposeSetLanguageMode(language, button): the title configures the
    // PSP system language at startup. The 3DS port keeps its own UI/input
    // configuration, so retain the guest request and report PSP success.
    // NID 0x36AA6E91 is confirmed as sceImposeSetLanguageMode.
    runtime.register_hle("sceImpose", 0x36AA6E91u,
        [state](psprecomp::Runtime &rt,
                                                      psprecomp::AllegrexContext &ctx) {
            state->impose_language_mode = ctx.gpr[4];
            state->impose_button_mode = ctx.gpr[5];
            ctx.set_gpr(2, kSuccess);
            rt.event("impose_language_mode_set", {
                {"language", state->impose_language_mode}, {"button", state->impose_button_mode}});
        });

    // sceUtilityLoadModule (NID 0x2A2B3DE0). The PSP firmware PRX modules
    // are not copied to the 3DS. Their services are provided by this runtime:
    // GE/SAS/audio paths have native HLE backends, while non-runtime modules
    // are only accepted when they belong to a known PSP module-ID family.
    // Keep the request visible in diagnostics so the next missing service is
    // actionable instead of stopping at the module loader itself.
    runtime.register_hle("sceUtility", 0x2A2B3DE0u,
        [state](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto module = ctx.gpr[4];
            if (!utility_module_known(module) || module >= state->utility_modules_loaded.size()) {
                ctx.set_gpr(2, 0x80111101u); // SCE_ERROR_MODULE_BAD_ID
                rt.event("utility_module_rejected", {{"module_id", module}});
                return;
            }
            const bool already_loaded = state->utility_modules_loaded[module];
            if (already_loaded) { ctx.set_gpr(2, 0x80111102u); return; }
            state->utility_modules_loaded[module] = true;
            ctx.set_gpr(2, kSuccess);
            rt.event("utility_module_virtualized", {
                {"module_id", module}, {"already_loaded", already_loaded}});
        });

    runtime.register_hle("sceUtility", 0xE49BFE92u,
        [state](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto module = ctx.gpr[4];
            if (!utility_module_known(module) || module >= state->utility_modules_loaded.size()) {
                ctx.set_gpr(2, 0x80111101u); return;
            }
            if (!state->utility_modules_loaded[module]) {
                ctx.set_gpr(2, 0x80111103u); return; // SCE_ERROR_MODULE_NOT_LOADED
            }
            state->utility_modules_loaded[module] = false;
            ctx.set_gpr(2, kSuccess);
            rt.event("utility_module_unloaded", {{"module_id", module}});
        });

    // LoadExecForUser exit callback registration.
    // Both NIDs are kept: 0x4AC57943 is the documented PSP
    // sceKernelRegisterExitCallback export; 0xA2479E5B is the
    // sceKernelRegisterExitCall symbol reported by this title's runtime
    // import diagnostics. Both use a callback UID in a0, not a guest
    // function pointer. Keep one implementation so the aliases behave alike.
    auto register_exit_callback = [&kernel, state](
        psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
        const auto callback_uid = static_cast<std::int32_t>(ctx.gpr[4]);
        if (!kernel.threads().get_callback(callback_uid)) {
            ctx.set_gpr(2, 0x800201A1u); // SCE_KERNEL_ERROR_UNKNOWN_CBID
            return;
        }
        state->registered_exit_callback = callback_uid;
        ctx.set_gpr(2, kSuccess);
        rt.event("exit_callback_registered", {{"callback_uid", static_cast<std::uint32_t>(callback_uid)}});
    };
    runtime.register_hle("LoadExecForUser", 0x4AC57943u, register_exit_callback);
    runtime.register_hle("LoadExecForUser", 0xA2479E5Bu, register_exit_callback);

    // LoadExecForUser::sceKernelExitGame. Stop the guest cleanly rather than
    // returning into an invalid continuation when the title requests exit.
    runtime.register_hle("LoadExecForUser", 0x05572A5Fu,
        [](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            ctx.set_gpr(2, kSuccess);
            rt.stop("sceKernelExitGame requested by the PSP title.");
        });

    // scePowerRegisterCallback: slots 0..15, or -1 for automatic allocation.
    // Callback notifications are not synthesized without a real power-state event.
    runtime.register_hle("scePower", 0x04B7766Eu,
        [&kernel, state](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto requested_slot = static_cast<std::int32_t>(ctx.gpr[4]);
            const auto callback_uid = static_cast<std::int32_t>(ctx.gpr[5]);
            if (!kernel.threads().get_callback(callback_uid)) {
                ctx.set_gpr(2, 0x800201A1u); // SCE_KERNEL_ERROR_UNKNOWN_CBID
                return;
            }
            std::int32_t slot = requested_slot;
            if (slot == -1) {
                slot = -1;
                for (std::size_t i = 0; i < state->power_callback_slots.size(); ++i) {
                    if (state->power_callback_slots[i] < 0) { slot = static_cast<std::int32_t>(i); break; }
                }
                if (slot < 0) {
                    ctx.set_gpr(2, 0x80020001u); // SCE_KERNEL_ERROR_ERROR: no free callback slot
                    return;
                }
            } else if (slot < 0 || slot >= static_cast<std::int32_t>(state->power_callback_slots.size())) {
                ctx.set_gpr(2, 0x800200D2u); // SCE_KERNEL_ERROR_ILLEGAL_ARGUMENT
                return;
            }
            const auto existing = state->power_callback_slots[static_cast<std::size_t>(slot)];
            if (existing >= 0 && existing != callback_uid) {
                ctx.set_gpr(2, 0x800200D2u); // SCE_KERNEL_ERROR_ILLEGAL_ARGUMENT
                return;
            }
            state->power_callback_slots[static_cast<std::size_t>(slot)] = callback_uid;
            ctx.set_gpr(2, requested_slot == -1 ? static_cast<std::uint32_t>(slot) : 0u);
            rt.event("power_callback_registered", {{"slot", static_cast<std::uint32_t>(slot)},
                {"callback_uid", static_cast<std::uint32_t>(callback_uid)}});
        });

    // sceSuspendForUser volatile-memory ABI (PSPSDK pspsuspend.h).
    // The output pointers may be null. Valid full words receive the fixed
    // guest address/size; this never allocates extra host memory.
    const auto write_volatile_outputs = [](psprecomp::Runtime &rt,
        std::uint32_t address_out, std::uint32_t size_out) {
        if (address_out && !(address_out & 3u) && rt.memory().contains(address_out, 4u))
            rt.memory().store32(address_out, kVolatileBase);
        if (size_out && !(size_out & 3u) && rt.memory().contains(size_out, 4u))
            rt.memory().store32(size_out, kVolatileSize);
    };
    const auto volatile_acquire = [state, &kernel, write_volatile_outputs](bool blocking,
        psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
        if (ctx.gpr[4] != 0u) { ctx.set_gpr(2, kInvalidMode); return; }
        if (!rt.memory().contains(kVolatileBase, kVolatileSize)) {
            ctx.set_gpr(2, kKernelIllegalAddress); return;
        }
        const auto address_out = ctx.gpr[5], size_out = ctx.gpr[6];
        if (!state->volatile_locked) {
            write_volatile_outputs(rt, address_out, size_out);
            state->volatile_locked = true;
            ctx.set_gpr(2, kSuccess);
            return;
        }
        if (!blocking) { ctx.set_gpr(2, kVolatileInUse); return; }
        auto &tm = kernel.threads();
        const auto *cur = tm.current_thread();
        if (!cur || cur->callback) { ctx.set_gpr(2, kCannotWait); return; }
        const auto ticket = ++state->volatile_ticket;
        state->volatile_waiters.push_back({cur->uid, ticket, address_out, size_out});
        p3p3ds::hle::WaitInfo wait{kVolatileWait, 1};
        wait.a = ticket;
        tm.block_current(rt, ctx, wait);
    };
    const auto volatile_lock = [volatile_acquire](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
        volatile_acquire(true, rt, ctx);
    };
    const auto volatile_try_lock = [volatile_acquire](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
        volatile_acquire(false, rt, ctx);
    };
    const auto volatile_unlock = [state, &kernel, write_volatile_outputs](
        psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
        if (ctx.gpr[4] != 0u) { ctx.set_gpr(2, kInvalidMode); return; }
        if (!state->volatile_locked) { ctx.set_gpr(2, kSemaOverflow); return; }
        state->volatile_locked = false;
        auto &tm = kernel.threads();
        while (!state->volatile_waiters.empty()) {
            const auto waiter = state->volatile_waiters.front();
            state->volatile_waiters.pop_front();
            const auto *thread = tm.get_thread(waiter.uid);
            // A released or terminated wait must not acquire the region.
            if (!thread || thread->status != p3p3ds::hle::InternalThreadState::Waiting ||
                thread->wait.type != kVolatileWait || thread->wait.object != 1 ||
                thread->wait.a != waiter.ticket) continue;
            write_volatile_outputs(rt, waiter.address_out, waiter.size_out);
            state->volatile_locked = true;
            tm.wake(rt, waiter.uid, 0);
            break; // FIFO handoff to exactly one waiter
        }
        ctx.set_gpr(2, kSuccess);
        tm.preempt_if_needed(rt, ctx);
    };
    runtime.register_hle("sceSuspendForUser", 0x3E0271D3u, volatile_lock);
    runtime.register_hle("sceSuspendForUser", 0xA14F40B2u, volatile_try_lock);
    runtime.register_hle("sceSuspendForUser", 0xA569E425u, volatile_unlock);
    // Legacy power aliases share the same lock, not a second memory region.
    runtime.register_hle("scePower", 0x23C31FFEu, volatile_lock);
    runtime.register_hle("scePower", 0xFA97A599u, volatile_try_lock);
    runtime.register_hle("scePower", 0xB3EDD801u, volatile_unlock);

    // Generic UMD waits, including timed/CB waits and cancellation.
    // Reuse ThreadManager for result propagation and timeout; a waiter is
    // only satisfied if an actual modeled drive state intersects its mask.
    const auto umd_wait = [state, &kernel](bool timed, bool callbacks,
        psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
        const auto mask = ctx.gpr[4];
        if (!(mask & kUmdWaitMask)) { ctx.set_gpr(2, kUmdInvalidArgument); return; }
        auto &tm = kernel.threads();
        if (mask & umd_drive_state(kernel)) {
            ctx.set_gpr(2, kSuccess);
            // check_callbacks models sceKernelCheckCallback, so substitute
            // this API's zero return in the saved callback continuation.
            if (callbacks && tm.check_callbacks(rt, ctx)) {
                auto *cur = tm.current_thread();
                if (cur && cur->callback) cur->callback->resume.set_gpr(2, kSuccess);
            }
            return;
        }
        const auto *cur = tm.current_thread();
        if (!cur || cur->callback) { ctx.set_gpr(2, kCannotWait); return; }
        std::uint64_t deadline = p3p3ds::hle::kNoDeadline;
        if (timed && ctx.gpr[5] != 0u) {
            auto delay = ctx.gpr[5];
            // Small UMD timers are quantized on the PSP.
            if (!callbacks && delay <= 1u) delay = 25u;
            else if (delay <= 209u) delay = 240u;
            deadline = tm.now() + delay;
        }
        auto &waiters = state->umd_waiters;
        // Clean entries which have timed out, terminated or been released.
        waiters.erase(std::remove_if(waiters.begin(), waiters.end(), [&](auto uid) {
            const auto *thread = tm.get_thread(uid);
            return uid == cur->uid || !thread || thread->wait.type != p3p3ds::hle::WaitType::Umd;
        }), waiters.end());
        waiters.push_back(cur->uid);
        p3p3ds::hle::WaitInfo wait{p3p3ds::hle::WaitType::Umd, 1, deadline, 0u, callbacks};
        wait.a = mask;
        tm.block_current(rt, ctx, wait);
    };
    const auto wake_umd = [state, &kernel](psprecomp::Runtime &rt, bool cancel) {
        auto &tm = kernel.threads();
        const auto drive = umd_drive_state(kernel);
        auto &waiters = state->umd_waiters;
        waiters.erase(std::remove_if(waiters.begin(), waiters.end(), [&](auto uid) {
            const auto *thread = tm.get_thread(uid);
            if (!thread || thread->wait.type != p3p3ds::hle::WaitType::Umd || thread->wait.object != 1)
                return true;
            if (!cancel && !(thread->wait.a & drive)) return false;
            tm.wake(rt, uid, cancel ? kUmdWaitCancel : 0);
            return true;
        }), waiters.end());
    };
    runtime.register_hle("sceUmdUser", 0x8EF08FCEu, [umd_wait](auto &rt, auto &ctx) {
        umd_wait(false, false, rt, ctx);
    });
    runtime.register_hle("sceUmdUser", 0x56202973u, [umd_wait](auto &rt, auto &ctx) {
        umd_wait(true, false, rt, ctx);
    });
    runtime.register_hle("sceUmdUser", 0x4A9E5E29u, [umd_wait](auto &rt, auto &ctx) {
        umd_wait(true, true, rt, ctx);
    });
    runtime.register_hle("sceUmdUser", 0x6AF9B50Au, [wake_umd, &kernel](auto &rt, auto &ctx) {
        wake_umd(rt, true);
        ctx.set_gpr(2, kSuccess);
        kernel.threads().preempt_if_needed(rt, ctx);
    });
    // Extend the mounted-disc activation implementation so it can complete
    // pending waits. No disc is manufactured if medium_present is false.
    runtime.register_hle("sceUmdUser", 0xC6183D47u, [wake_umd, &kernel](auto &rt, auto &ctx) {
        const auto mode = ctx.gpr[4], alias_ptr = ctx.gpr[5];
        std::uint32_t result = kUmdInvalidArgument;
        if (rt.memory().contains(alias_ptr, 7u)) {
            try { result = kernel.umd().activate(mode, rt.memory().read_c_string(alias_ptr, 7u)); }
            catch (const psprecomp::Error &) {}
        }
        ctx.set_gpr(2, result);
        if (result != kSuccess) return;
        const auto status = umd_drive_state(kernel);
        const auto callback = kernel.umd().registered_callback();
        if (callback) (void)kernel.threads().notify_callback(rt, callback, status);
        wake_umd(rt, false);
        rt.event("umd_activate", {{"mode",mode}, {"result",result}, {"status",status}});
        kernel.threads().preempt_if_needed(rt, ctx);
    });

    // IoFileMgrForUser::sceIoDevctl (NID 0x54F5FB11).
    // Devctl is driver-specific: never report success for an unknown command.
    // Capture the full six-argument PSP ABI (a0-a3 plus two stack arguments)
    // so the exact disc0:/ms0: command can be implemented from hardware evidence.
    runtime.register_hle("IoFileMgrForUser", 0x54F5FB11u,
        [&kernel](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto device_address = ctx.gpr[4];
            std::string device;
            if (device_address == 0u || !rt.memory().contains(device_address, 1u)) {
                ctx.set_gpr(2, kKernelIllegalAddress);
                return;
            }
            bool terminated = false;
            for (std::uint32_t i = 0; i < 64u && rt.memory().contains(device_address + i, 1u); ++i) {
                const auto ch = static_cast<char>(rt.memory().load8(device_address + i));
                if (ch == '\0') { terminated = true; break; }
                device.push_back(ch);
            }
            if (!terminated) {
                ctx.set_gpr(2, kKernelIllegalAddress);
                return;
            }

            const auto sp = ctx.gpr[29];
            std::uint32_t output = 0u;
            std::uint32_t output_size = 0u;
            if (sp != 0u && rt.memory().contains(sp + 16u, 8u)) {
                output = rt.memory().load32(sp + 16u);
                output_size = rt.memory().load32(sp + 20u);
            }
            const bool mounted = kernel.io().resolve(device).has_value();
            const auto result = mounted ? 0x80020325u : 0x80020321u; // unsupported / no such device
            ctx.set_gpr(2, result);
            rt.event("io_devctl_unhandled", {
                {"command", ctx.gpr[5]}, {"input", ctx.gpr[6]}, {"input_size", ctx.gpr[7]},
                {"output", output}, {"output_size", output_size},
                {"device_mounted", mounted ? 1u : 0u}, {"result", result}}, device);
        });

    // StdioForUser standard descriptors are fixed PSP file IDs.
    runtime.register_hle("StdioForUser", 0x172D316Eu,
        [](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) { ctx.set_gpr(2, 0u); });
    runtime.register_hle("StdioForUser", 0xA6BAB2E9u,
        [](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) { ctx.set_gpr(2, 1u); });
    runtime.register_hle("StdioForUser", 0xF78BA90Au,
        [](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) { ctx.set_gpr(2, 2u); });

    // sceKernelGetCallbackCount returns the pending notification count for
    // the requested callback UID; an unknown UID remains a kernel error.
    runtime.register_hle("ThreadManForUser", 0x2A3D44FFu,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            const auto uid = static_cast<std::int32_t>(ctx.gpr[4]);
            const auto *callback = kernel.threads().get_callback(uid);
            ctx.set_gpr(2, callback ? static_cast<std::uint32_t>(callback->notify_count) : 0x800201A1u);
        });

    // sceCtrlSetSamplingCycle (PSPSDK: 0 or 5555..20000 us; returns previous value).
    // The current host HID sampler is VBlank-driven, so this preserves the PSP
    // guest-visible setting while retaining deterministic frame-boundary input.
    runtime.register_hle("sceCtrl", 0x6A2774F3u,
        [state](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            const auto requested = static_cast<std::int32_t>(ctx.gpr[4]);
            if (requested != 0 && (requested < 5555 || requested > 20000)) {
                ctx.set_gpr(2, 0x800001FEu); // SCE_KERNEL_ERROR_INVALID_VALUE
                return;
            }
            const auto previous = state->ctrl_sampling_cycle;
            state->ctrl_sampling_cycle = static_cast<std::uint32_t>(requested);
            ctx.set_gpr(2, previous);
        });

    // sceCtrlGetIdleCancelThreshold writes two optional int32 pointers.
    runtime.register_hle("sceCtrl", 0x687660FAu,
        [&kernel](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto idle_reset = ctx.gpr[4];
            const auto idle_back = ctx.gpr[5];
            auto &memory = rt.memory();
            constexpr std::uint32_t kPrivRequired = 0x8002013Au;
            for (const auto address : {idle_reset, idle_back}) {
                if (address != 0u && (address & 3u) != 0u) {
                    ctx.set_gpr(2, kPrivRequired);
                    return;
                }
                if (address != 0u && !memory.contains(address, 4u)) {
                    ctx.set_gpr(2, kKernelIllegalAddress);
                    return;
                }
            }
            if (idle_reset) memory.store32(idle_reset, static_cast<std::uint32_t>(kernel.input().idle_unhold));
            if (idle_back) memory.store32(idle_back, static_cast<std::uint32_t>(kernel.input().idle_hold));
            ctx.set_gpr(2, kSuccess);
        });

    // scePowerGetCpuClockFrequencyInt reports the emulated PSP CPU clock.
    // Keep the guest-visible value at the PSP's normal maximum (333 MHz);
    // this is not the physical ARM11 clock and does not alter host performance.
    runtime.register_hle("scePower", 0xFDB5BFE9u,
        [](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            ctx.set_gpr(2, 333u);
        });

    // Pointer form writes an SceKernelSysClock (two little-endian u32s).
    // The upstream Wide and Low NIDs return the time directly in registers.
    runtime.register_hle("ThreadManForUser", 0xDB738F35u,
        [&kernel](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto address = ctx.gpr[4];
            if (!address || (address & 3u) || !rt.memory().contains(address,8u)) {
                ctx.set_gpr(2,kKernelIllegalAddress); return;
            }
            const auto value = kernel.threads().now();
            rt.memory().store32(address,static_cast<std::uint32_t>(value));
            rt.memory().store32(address+4u,static_cast<std::uint32_t>(value >> 32u));
            ctx.set_gpr(2,kSuccess);
        });

    // Stack distance uses the live PSP stack pointer, not the host ARM stack.
    runtime.register_hle("ThreadManForUser", 0xD13BDE95u,
        [&kernel](auto &, auto &ctx) {
            const auto *thread = kernel.threads().current_thread();
            if (!thread) { ctx.set_gpr(2,0x80020198u); return; }
            const auto sp = ctx.gpr[29], base = thread->stack_address;
            ctx.set_gpr(2,sp >= base ? sp-base : base-sp);
        });
    // Free-size is the stack high-water mark, distinct from the current SP:
    // scan the untouched 0xFF fill after the reserved UID prefix.
    runtime.register_hle("ThreadManForUser", 0x52089CA1u,
        [&kernel](auto &rt, auto &ctx) {
            const auto uid = static_cast<std::int32_t>(ctx.gpr[4]);
            const auto *thread = uid ? kernel.threads().get_thread(uid) : kernel.threads().current_thread();
            if (!thread) { ctx.set_gpr(2,0x80020198u); return; }
            const auto base=thread->stack_address, size=thread->stack_size;
            std::uint32_t bytes=0;
            if (size>16u && rt.memory().contains(base,size)) {
                while (bytes<size-16u && rt.memory().load8(base+16u+bytes)==0xFFu) ++bytes;
            }
            ctx.set_gpr(2,bytes & ~3u);
        });
    runtime.register_hle("ThreadManForUser", 0x3B183E26u,
        [&kernel](auto &, auto &ctx) {
            const auto *thread=kernel.threads().get_thread(static_cast<std::int32_t>(ctx.gpr[4]));
            using State=p3p3ds::hle::InternalThreadState;
            if (!thread) { ctx.set_gpr(2,0x80020198u); return; }
            if (thread->status==State::Dormant) { ctx.set_gpr(2,0x800201A2u); return; }
            if (thread->status!=State::Stopped) { ctx.set_gpr(2,0x800201A4u); return; }
            ctx.set_gpr(2,static_cast<std::uint32_t>(thread->exit_status));
        });
    const auto terminate=[&kernel](bool delete_after, auto &rt, auto &ctx) {
        auto &threads=kernel.threads();
        const auto result=threads.terminate_thread(rt,static_cast<std::int32_t>(ctx.gpr[4]),delete_after);
        ctx.set_gpr(2,static_cast<std::uint32_t>(result));
        if (!result) threads.preempt_if_needed(rt,ctx);
    };
    runtime.register_hle("ThreadManForUser", 0x616403BAu, [terminate](auto &rt,auto &ctx){terminate(false,rt,ctx);});
    runtime.register_hle("ThreadManForUser", 0x383F7BCCu, [terminate](auto &rt,auto &ctx){terminate(true,rt,ctx);});

    // ThreadManForUser::sceKernelReferSemaStatus (PSPSDK SceKernelSemaInfo,
    // 56 bytes: size, name[32], attr, init/current/max counts, waiters).
    runtime.register_hle("ThreadManForUser", 0xBC6FEBC5u,
        [&kernel](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            constexpr std::uint32_t kInfoSize = 56u;
            const auto uid = static_cast<std::int32_t>(ctx.gpr[4]);
            const auto address = ctx.gpr[5];
            auto &memory = rt.memory();
            if (address == 0u || !memory.contains(address, 4u) ||
                memory.load32(address) < kInfoSize ||
                !memory.contains(address, kInfoSize)) {
                ctx.set_gpr(2, static_cast<std::uint32_t>(kKernelIllegalAddress));
                return;
            }
            const auto *sema = kernel.threads().get_sema(uid);
            if (sema == nullptr) {
                ctx.set_gpr(2, 0x80020199u); // SCE_KERNEL_ERROR_UNKNOWN_SEMID
                return;
            }
            memory.store32(address + 0u, kInfoSize);
            for (std::uint32_t i = 0; i < 32u; ++i) {
                const auto ch = i < sema->name.size()
                    ? static_cast<std::uint8_t>(sema->name[i]) : 0u;
                memory.store8(address + 4u + i, ch);
            }
            memory.store32(address + 36u, sema->attr);
            memory.store32(address + 40u, static_cast<std::uint32_t>(sema->init));
            memory.store32(address + 44u, static_cast<std::uint32_t>(sema->count));
            memory.store32(address + 48u, static_cast<std::uint32_t>(sema->max));
            memory.store32(address + 52u, static_cast<std::uint32_t>(sema->waiters.size()));
            ctx.set_gpr(2, kSuccess);
        });

    // ThreadManForUser::sceKernelReferEventFlagStatus (PSPSDK
    // SceKernelEventFlagInfo, 52 bytes).
    runtime.register_hle("ThreadManForUser", 0xA66B0120u,
        [&kernel](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            constexpr std::uint32_t kInfoSize = 52u;
            const auto uid = static_cast<std::int32_t>(ctx.gpr[4]);
            const auto address = ctx.gpr[5];
            auto &memory = rt.memory();
            if (address == 0u || !memory.contains(address, 4u) ||
                memory.load32(address) < kInfoSize ||
                !memory.contains(address, kInfoSize)) {
                ctx.set_gpr(2, static_cast<std::uint32_t>(kKernelIllegalAddress));
                return;
            }
            const auto *flag = kernel.threads().get_event_flag(uid);
            if (flag == nullptr) {
                ctx.set_gpr(2, 0x8002019Au); // SCE_KERNEL_ERROR_UNKNOWN_EVFID
                return;
            }
            memory.store32(address + 0u, kInfoSize);
            for (std::uint32_t i = 0; i < 32u; ++i) {
                const auto ch = i < flag->name.size()
                    ? static_cast<std::uint8_t>(flag->name[i]) : 0u;
                memory.store8(address + 4u + i, ch);
            }
            memory.store32(address + 36u, flag->attr);
            memory.store32(address + 40u, flag->init);
            memory.store32(address + 44u, flag->bits);
            memory.store32(address + 48u, static_cast<std::uint32_t>(flag->waiters.size()));
            ctx.set_gpr(2, kSuccess);
        });

    // sceRtcGetCurrentTick writes a SceRtcTick (u64) to a0.
    runtime.register_hle("sceRtc", 0x3F7AD767u,
        [&kernel](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto address = ctx.gpr[4];
            if (address == 0u || !rt.memory().contains(address, 8u)) {
                ctx.set_gpr(2, kIllegalAddress);
                return;
            }
            const auto tick = kPspEpochOffsetUs
                + static_cast<std::uint64_t>(kVirtualEpochUnixSeconds) * 1000000ull
                + kernel.threads().now();
            store_u64(rt.memory(), address, tick);
            ctx.set_gpr(2, kSuccess);
        });

    // sceRtcGetCurrentClockLocalTime writes ScePspDateTime:
    // u16 year, month, day, hour, minute, second; u32 microsecond.
    runtime.register_hle("sceRtc", 0xE7C27D1Bu,
        [&kernel](psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
            const auto address = ctx.gpr[4];
            if (address == 0u || !rt.memory().contains(address, 16u)) {
                ctx.set_gpr(2, kIllegalAddress);
                return;
            }
            using namespace std::chrono;
            const auto elapsed_us = kernel.threads().now();
            const auto whole_seconds = kVirtualEpochUnixSeconds
                + static_cast<std::int64_t>(elapsed_us / 1000000ull);
            const auto local = sys_seconds{seconds{whole_seconds}}
                + minutes{kernel.system_params().timezone_minutes};
            const auto day = floor<days>(local);
            const year_month_day date{day};
            const hh_mm_ss time_of_day{local - day};
            auto &memory = rt.memory();
            store_u16(memory, address + 0u, static_cast<std::uint16_t>(static_cast<int>(date.year())));
            store_u16(memory, address + 2u, static_cast<std::uint16_t>(static_cast<unsigned>(date.month())));
            store_u16(memory, address + 4u, static_cast<std::uint16_t>(static_cast<unsigned>(date.day())));
            store_u16(memory, address + 6u, static_cast<std::uint16_t>(time_of_day.hours().count()));
            store_u16(memory, address + 8u, static_cast<std::uint16_t>(time_of_day.minutes().count()));
            store_u16(memory, address + 10u, static_cast<std::uint16_t>(time_of_day.seconds().count()));
            memory.store32(address + 12u, static_cast<std::uint32_t>(elapsed_us % 1000000ull));
            ctx.set_gpr(2, kSuccess);
        });
}

} // namespace ben10
