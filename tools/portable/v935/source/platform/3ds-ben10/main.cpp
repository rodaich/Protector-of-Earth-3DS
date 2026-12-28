#ifdef PSP_V361_CALLBACK_STACK
#include "psp_ge_callback_stack_v361.hpp"
#endif
#ifdef PSP_V359_REGISTERS
#include "psp_ge_redundant_v359.hpp"
#endif
#ifdef PSP_V137_SCHEDULER_PROOF
#include "psp_scheduler_v137.hpp"
#endif
#if defined(PSP_V130_NATIVE_LEAF) || defined(PSP_V158_DIRECT_LEAF)
#include "psp_native_leaf_v130.hpp"
#endif
#ifdef PSP_V171_VM_CENSUS
#include "psp_vm_profile_v171.hpp"
#endif
#ifdef PSP_V117_SNAPSHOT_REPLAY
#include "psp_snapshot_replay_v117.hpp"
#endif
#ifdef PSP_V112_NULL_FINISH_CENSUS
#include "psp_ge_null_finish_v112.hpp"
#endif
#ifdef PSP_V103_DIRECT_TRIANGLES
#include "psp_deferred_triangles_v103.hpp"
#endif
#ifdef PSP_V101_INDEX_CACHE
#include "psp_sequential_index_v101.hpp"
#endif
#ifdef PSP_V97_CHAIN_PROFILE
#include "psp_aot_chain_v97.hpp"
#endif
#ifdef PSP_V88_GE_WINDOW
#include "psp_ge_window_v88.hpp"
#endif
#ifdef PSP_V86_COPY_LOOP
#include "psp_aot_copy_v86.hpp"
#endif
#include "psp_v59_palette.hpp"
#ifdef PSP_V788_HUD_TRACE
#include "psp_touch_omnitrix_v788.hpp"
#ifdef PSP_V789_HUD_ROUTER
#include "psp_hud_router_v789.hpp"
#endif
#endif
#include "psp_audio_copy_slot_v342.hpp"
#include "psp_atrac_cache_stats_v578.hpp"
#include "psp_apz_v639.hpp"
#ifdef PSP_V606_EXACT_TEXTURE
#include "psp_exact_texture_bank_v606.hpp"
#endif
#ifdef PSP_V450_CORE3_COPY
#include "psp_core3_copy_v450.hpp"
#endif
#ifdef PSP_V81_EXTENDED_HEAP
#include "psp_heap_v81.hpp"
#endif
#ifdef PSP_V75_DMA_OVERLAP
#include "psp_dma_v75.hpp"
#endif
#ifdef PSP_V64_PARALLEL_PACK
#include "psp_core2_pack_v64.hpp"
#include "psp_core2_queue_v67.hpp"
#include "psp_frame_hist_v64.hpp"
#endif
#ifdef PSP_GE_V48
#include "../../runtime/ben10/psp_v48.hpp"
#endif
#include <3ds.h>
#include <citro3d.h>
#include <3ds/ndsp/ndsp.h>
#include <3ds/ndsp/channel.h>
#include <3ds/services/apt.h>
#include <3ds/allocator/mappable.h>
#ifdef PSP_V442_AUDIO_FLUSH
#include "psp_audio_flush_v442.hpp"
#endif

#include "psp_ge_c3d_startup.hpp"
#include "psp_ge_hle_renderer.hpp"
#ifdef PSP_GE_V30
#include "gpu_renderer.hpp"
#include "psp_loose_v30.hpp"
#endif
#if defined(PSP_ISO_PLAN_V6) && defined(PSP_GENERIC_AOT)
#include "generated_iso_plan.hpp"
#endif
#include "psp_display_presenter.hpp"
#ifdef PSP_V405_PGO_GEN
#include "psp_pgo_dump_v405.hpp"
#endif
#include "psp_sas_arithmetic_v319.hpp"
#include "psp_sas_voice_view_v344.hpp"
#include "psp_sas_vag_v347.hpp"
#ifdef PSP_V425_VAG_DSP
#include "psp_sas_decode_v425.hpp"
#endif
#include "psp_sas_parallel_suffix_v357.hpp"
#ifdef PSP_V356_HOT_DISPATCH
#include "psp_hot_dispatch_v356.hpp"
#endif
#include "psp_snapshot_group_copy_v349.hpp"
#ifdef PSP_V318_SOURCE
#include "psp_ge_command_batch_v318.hpp"
#include "p3p3ds/profile.hpp"
#endif
#ifdef PSP_V291_PRIM_FAST
#include "psp_ge_prim_fast_v291.hpp"
#endif
#ifdef PSP_V292_PGO_GEN
#include "psp_pgo_dump_v292.hpp"
#endif
#ifdef PSP_V293_QA_LOG
#include "psp_qa_log_v293.hpp"
#endif
#ifdef PSP_V288_CLOCK_PROFILE
#include "psp_clock_phase_v288.hpp"
#endif
#ifdef PSP_V289_DISPLAY_PROFILE
#include "psp_display_phase_v289.hpp"
#endif
#include "psp_media_v15.hpp"
#include "psp_cache_prefetch_v690.hpp"
#include "psp_avc_native_rows_v670.hpp"
#include "psp_runtime_v21.hpp"
#ifdef PSP_GE_V27
#include "psp_raster_v27.hpp"
#endif
#ifdef PSP_GE_V29
#include "psp_shade_v29.hpp"
#endif
#ifdef PSP_GE_V28
#include "psp_progress_v28.hpp"
#endif
#ifdef PSP_GE_V26
#include "psp_texture_v26.hpp"
#endif
#ifdef PSP_GE_V25
#include "psp_save_v25.hpp"
#endif
#ifdef PSP_GE_V24
#include "psp_ge_v24.hpp"
#ifdef PSP_GE_V41
#include "psp_hot_v41.hpp"
#ifdef PSP_V446_GPU_FLUSH
#include "psp_gpu_flush_v446.hpp"
#endif
#ifdef PSP_V445_GE_PACK
#include "psp_ge_pack_v445.hpp"
#endif
#ifdef PSP_V444_BLOCK_PROFILE
#include "psp_block_profile_v444.hpp"
#endif
#ifdef PSP_V441_PARALLEL_BURST
#include "psp_parallel_burst_v441.hpp"
#ifdef PSP_V443_BALANCED_BURST
#include "psp_parallel_burst_v443.hpp"
#endif
#endif
#ifdef PSP_V440_VM_DENSE
#include "psp_v440_mode.hpp"
#endif
#ifdef PSP_V439_VM_CENSUS
#include "psp_vm_census_v439.hpp"
#endif
#ifdef PSP_V438_VM_DISPATCH
#include "psp_v438_mode.hpp"
#endif
#ifdef PSP_V435_BLOCK_PROFILE
#include "psp_block_profile_v435.hpp"
#endif
#ifdef PSP_V437_HOT_SPAN
#include "psp_v437_mode.hpp"
#endif
#ifdef PSP_V436_UNIT0_LOOP
#include "psp_loop_v436.hpp"
#endif
#ifdef PSP_V434_BLOCK_PROFILE
#include "psp_block_profile_v434.hpp"
#endif
#ifdef PSP_V433_UNIT24_COMBINED
#include "psp_v433_mode.hpp"
#endif
#ifdef PSP_V432_UNIT24_SPAN
#include "psp_v432_mode.hpp"
#endif
#ifdef PSP_V431_BLOCK_PROFILE
#include "psp_block_profile_v431.hpp"
#endif
#ifdef PSP_V429_SNAPSHOT_ADD
#include "psp_snapshot_add_v429.hpp"
#endif
#ifdef PSP_V428_SNAPSHOT_LOOKUP
#include "psp_snapshot_lookup_v428.hpp"
#endif
#ifdef PSP_V422_SAS_OUTPUT
#include "psp_sas_output_v422.hpp"
#endif
#ifdef PSP_V423_VAG_BLOCK
#include "psp_sas_block_v423.hpp"
#ifdef PSP_V424_VAG_LEVEL
#include "psp_sas_level_v424.hpp"
#endif
#endif
#ifdef PSP_V421_SAS_PITCH
#include "psp_sas_pitch_v421.hpp"
#endif
#ifdef PSP_V420_VAG_CACHE
#include "psp_sas_vag_cache_v420.hpp"
#endif
#ifdef PSP_V419_SAS_STABLE
#include "psp_sas_stable_v419.hpp"
#endif
#ifdef PSP_V418_GENERIC_MEMORY
#include "psp_v418_mode.hpp"
#endif
#ifdef PSP_V416_COMBINED
#include "psp_v399_mode.hpp"
#include "psp_v400_copy_loop.hpp"
#include "psp_matrix_v402.hpp"
#include "psp_v403_mode.hpp"
#include "psp_trans_leaf_v397.hpp"
#include "psp_v401_mode.hpp"
#include "psp_v416_mode.hpp"
#endif
#ifdef PSP_V415_COMBINED
#include "psp_v399_mode.hpp"
#include "psp_v400_copy_loop.hpp"
#include "psp_matrix_v402.hpp"
#include "psp_v403_mode.hpp"
#include "psp_trans_leaf_v397.hpp"
#include "psp_v401_mode.hpp"
#include "psp_v415_mode.hpp"
#endif
#ifdef PSP_V413_MATRIX_CACHE
#include "psp_v399_mode.hpp"
#include "psp_v400_copy_loop.hpp"
#include "psp_matrix_v402.hpp"
#include "psp_v403_mode.hpp"
#include "psp_matrix_cache_v413.hpp"
#endif
#ifdef PSP_V406_MATRIX_AUDIT
#include "psp_v399_mode.hpp"
#include "psp_v400_copy_loop.hpp"
#include "psp_matrix_v402.hpp"
#include "psp_v403_mode.hpp"
#include "psp_matrix_audit_v406.hpp"
#endif
#ifdef PSP_V411_PAIR_STACK
#include "psp_v399_mode.hpp"
#include "psp_v400_copy_loop.hpp"
#include "psp_matrix_v402.hpp"
#include "psp_v403_mode.hpp"
#include "psp_v411_mode.hpp"
#endif
#ifdef PSP_V408_COMBINED
#include "psp_v399_mode.hpp"
#include "psp_v400_copy_loop.hpp"
#include "psp_matrix_v402.hpp"
#include "psp_v403_mode.hpp"
#include "psp_trans_leaf_v397.hpp"
#include "psp_v401_mode.hpp"
#endif
#ifdef PSP_V403_FORWARD
#include "psp_v399_mode.hpp"
#include "psp_v400_copy_loop.hpp"
#include "psp_matrix_v402.hpp"
#include "psp_v403_mode.hpp"
#endif
#ifdef PSP_V402_DIRECT_MATRIX
#include "psp_v399_mode.hpp"
#include "psp_v400_copy_loop.hpp"
#include "psp_matrix_v402.hpp"
#endif
#ifdef PSP_V400_VFPU_COPY
#include "psp_v399_mode.hpp"
#include "psp_v400_copy_loop.hpp"
#endif
#ifdef PSP_V398_BLOCK_PROFILE
#include "psp_block_profile_v398.hpp"
#endif
#ifdef PSP_V396_NATIVE_FULL
#include "psp_native_full_v396.hpp"
#endif
#ifdef PSP_V395_OWNER_TIME
#include "psp_owner_time_v395.hpp"
#endif
#ifdef PSP_V360_GE_PROFILE
#include "psp_ge_owner_profile_v360.hpp"
#endif
#ifdef PSP_GE_V149
#include "psp_ge_mixed_v149.hpp"
#endif
#endif
#endif
#include "psp_memory_layout.hpp"
#include "psp_frame_budget_v492.hpp"
#include "psp_pcm_stretch_v476.hpp"
#include "psp_pcm_pace_v476.hpp"
#include "psp_audio_slot_pool_v480.hpp"
#include <new>
#include "psp_stall_snapshot_v524.hpp"
#ifdef PSP_V474_WAD_PROBE
#include "psp_wad_probe_v474.hpp"
#ifdef PSP_GE_V44
#include "psp_packed_vertices_v44.hpp"
#endif
#endif
#include "ben10_sha256.hpp"
#include "ge_worker_launch.hpp"
#include "savedata_picker.hpp"
#include "p3p3ds/hle/savedata.hpp"
#include "psprecomp/elf32.hpp"
#include "psprecomp/runtime.hpp"
#ifdef PSP_V265_PLAIN_CACHE
#include "psp_ge_plain_run_cache_v265.hpp"
#endif
#ifdef PSP_V263_EXCLUSIVE_PROFILE
#include "psp_native_exclusive_profile_v263.hpp"
#endif
#include "p3p3ds/kernel_state.hpp"
#include "p3p3ds/input.hpp"
#include "p3p3ds/interpreter.hpp"
#include "p3p3ds/vfs.hpp"
#include "p3p3ds/hle/threadman.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <mutex>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <filesystem>
#include <memory>
#include <malloc.h>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace psprecomp {
void register_generated_functions(Runtime &runtime);
void apply_generated_patches(GuestMemory &memory);
}

extern "C" {
u32 __stacksize__ = 1024u * 1024u;
// The single-auto-heap path in some libctru versions can request more
// than the 96 MiB virtual application-heap window. Reserve headroom,
// cap both arenas and retry smaller allocations before main() runs.
u32 __ctru_heap_size = 0u;
u32 __ctru_linear_heap_size = 0u;
#ifdef PSP_GENERIC_ISO_LAUNCHER
u32 __ctru_heap = 0;
u32 __ctru_linear_heap = 0;
#ifdef PSP_V81_EXTENDED_HEAP
u32 v81_budget=0,v81_app_cap=0,v81_linear_cap=0;
#endif
extern char *fake_heap_start;
extern char *fake_heap_end;

void __system_allocateHeaps(void) {
    constexpr u32 MiB = 1024u * 1024u;
    constexpr u32 reserve = 4u * MiB;
#ifndef PSP_V81_EXTENDED_HEAP
    constexpr u32 app_cap = 72u * MiB;
#endif
#ifdef PSP_GENERIC_AOT_PICA200
    constexpr u32 linear_cap = 12u * MiB;
#else
    constexpr u32 linear_cap = 8u * MiB;
#endif
    Handle limit = 0;
    s64 maximum = 0, used = 0;
    ResourceLimitType type = RESLIMIT_COMMIT;
    u32 available = 40u * MiB; // conservative fallback if querying fails
    if (R_SUCCEEDED(svcGetResourceLimit(&limit, CUR_PROCESS_HANDLE))) {
        const Result a = svcGetResourceLimitLimitValues(&maximum, limit, &type, 1);
        const Result b = svcGetResourceLimitCurrentValues(&used, limit, &type, 1);
        svcCloseHandle(limit);
        if (R_SUCCEEDED(a) && R_SUCCEEDED(b) && maximum > used)
            available = static_cast<u32>(maximum - used) & ~0xFFFu;
    }
    const u32 budget = available > reserve ? available - reserve : available;
#ifdef PSP_V81_EXTENDED_HEAP
    const auto v81_caps=psp::v81::choose(budget,
#ifdef PSP_GENERIC_AOT_PICA200
        true
#else
        false
#endif
    );
    const u32 app_cap=v81_caps.application;
    v81_budget=budget;v81_app_cap=app_cap;v81_linear_cap=v81_caps.linear;
#endif
    u32 linear = budget / 6u;
    if (linear > linear_cap) linear = linear_cap;
#if defined(PSP_GE_V33) && defined(PSP_GENERIC_AOT_PICA200)
    // Expand linear memory only if at least 64 MiB remains for guest RAM,
    // AOT/HLE services, audio and general allocations. Small apps retain V32.
    constexpr u32 v33_app_floor=64u*MiB;
#ifdef PSP_V81_EXTENDED_HEAP
    const u32 v33_linear_cap=v81_caps.linear;
#else
    constexpr u32 v33_linear_cap=20u*MiB;
#endif
    if (budget>v33_app_floor && budget-v33_app_floor>linear) {
        linear=std::min(v33_linear_cap,budget-v33_app_floor);
    }
#endif
    linear &= ~0xFFFu;
    // Reserve GPU/DSP contiguous memory first, before the general heap.
    for (; linear >= 2u * MiB; linear = (linear - MiB) & ~0xFFFu) {
        if (R_SUCCEEDED(svcControlMemory(&__ctru_linear_heap, 0, 0, linear,
                MEMOP_ALLOC_LINEAR, static_cast<MemPerm>(MEMPERM_READ | MEMPERM_WRITE)))) {
            __ctru_linear_heap_size = linear;
            break;
        }
    }
    if (!__ctru_linear_heap_size) svcBreak(USERBREAK_PANIC);
    u32 app = budget > __ctru_linear_heap_size ? budget - __ctru_linear_heap_size : 0;
    if (app > app_cap) app = app_cap;
    app &= ~0xFFFu;
    for (; app >= 8u * MiB; app -= 4u * MiB) {
        if (R_SUCCEEDED(svcControlMemory(&__ctru_heap, OS_HEAP_AREA_BEGIN, 0, app,
                MEMOP_ALLOC, static_cast<MemPerm>(MEMPERM_READ | MEMPERM_WRITE)))) {
            __ctru_heap_size = app;
            break;
        }
    }
    if (!__ctru_heap_size) svcBreak(USERBREAK_PANIC);
    mappableInit(OS_MAP_AREA_BEGIN, OS_MAP_AREA_END);
    fake_heap_start = reinterpret_cast<char *>(__ctru_heap);
    fake_heap_end = fake_heap_start + __ctru_heap_size;
}
#endif
}

namespace {
Thread g_ge_worker_thread = nullptr;
bool g_ge_worker_started = false;
std::atomic<int> g_ge_worker_core_raw{-1};
std::atomic<int> g_ge_worker_ideal{-1};
static int checked_core(int raw) { return raw >= 0 && raw <= 3 ? raw : -1; }
#ifndef BEN10_GE_WORKER_MODE
#define BEN10_GE_WORKER_MODE 0
#endif
#ifndef BEN10_FRONTIER_DIAGNOSTICS
#define BEN10_FRONTIER_DIAGNOSTICS 0
#endif
ben10::GeWorkerLaunch g_ge_launch; // outlives a worker scheduled late
ben10::GeWorkerLaunch g_copy_launch339;
std::atomic<int> g_copy_raw339{-1},g_copy_ideal339{-1};
Thread g_copy_thread339=nullptr;
struct CopyPlatform339 {
    bool create(void(*fn)(void*),void* arg,void*& handle){
        // Audio is priority 0x30 on core1, remains higher priority.
        handle=threadCreate(fn,arg,48u*1024u,0x38,1,false);
        return handle!=nullptr;
    }
    std::uint64_t now_ms(){return svcGetSystemTick()/268112ULL;}
    void sleep_ms(unsigned ms){svcSleepThread(static_cast<s64>(ms)*1000000LL);}
};
struct Ctr3dsThreadPlatform {
    bool create(void (*fn)(void *), void *arg, void *&handle) {
        std::printf("[GE] Creating core 2 thread...\n");
        Thread thread = threadCreate(fn, arg, 96u * 1024u, 0x30, 2, false);
        std::printf("[GE] threadCreate returned %s\n", thread ? "OK" : "failure");
        handle = thread;
        return thread != nullptr;
    }
    std::uint64_t now_ms() { return svcGetSystemTick() / 268112ULL; }
    void sleep_ms(unsigned ms) { svcSleepThread(static_cast<s64>(ms) * 1000000LL); }
};
#ifdef PSP_GENERIC_ISO_LAUNCHER
constexpr const char *kRoot = "sdmc:/3ds/psp-iso";
#define PSP_REPORT_ROOT "sdmc:/3ds/psp-iso"
std::map<std::uint32_t, std::pair<std::string, std::uint32_t>> g_static_imports;
void interpreted_import(psprecomp::Runtime &rt, psprecomp::AllegrexContext &ctx) {
    const auto it = g_static_imports.find(ctx.pc);
    if (it == g_static_imports.end()) { rt.stop("Unbound ELF import"); return; }
    const auto token = psprecomp::capture_runtime_execution_context();
    const auto pc = ctx.pc, ra = ctx.gpr[31];
    try {
        rt.invoke_import(it->second.first, it->second.second, ctx);
    } catch (const std::bad_alloc &) {
        if (auto *file = std::fopen(PSP_REPORT_ROOT "/boot-report.txt", "a")) {
            const auto heap = mallinfo();
            std::fprintf(file, "allocation_import=%s nid=%08lX pc=%08lX heap_used=%lu heap_free=%lu\n",
                it->second.first.c_str(), static_cast<unsigned long>(it->second.second),
                static_cast<unsigned long>(pc), static_cast<unsigned long>(heap.uordblks),
                static_cast<unsigned long>(heap.fordblks));
            std::fclose(file);
        }
        throw;
    }
    if (!rt.stopped() && psprecomp::runtime_execution_context_matches(token) && ctx.pc == pc)
        ctx.pc = ra;
}
#else
constexpr const char *kRoot = "sdmc:/3ds/ben10";
#define PSP_REPORT_ROOT "sdmc:/3ds/ben10"
#endif
constexpr std::uint32_t kStackBase = 0x09FF0000u;
constexpr std::uint32_t kStackSize = 0x10000u;
constexpr std::uint32_t kStackTop = kStackBase + kStackSize;
constexpr std::uint32_t kStackPointer = kStackTop - 0x100u;
constexpr std::uint32_t kLoadBase = BEN10_PSP_LOAD_BASE;
constexpr std::uint32_t kThreadReturn = p3p3ds::hle::ThreadManager::kThreadReturnSentinel;
#ifndef BEN10_EXPECTED_BOOT_SHA256
#define BEN10_EXPECTED_BOOT_SHA256 ""
#endif
constexpr const char *kExpectedBootSha256 = BEN10_EXPECTED_BOOT_SHA256;
// Normal frame clear after confirming the Citro3D -> GFX_TOP presentation path.
constexpr std::uint32_t kGeOutputClearColor = 0x000000FFu;
constexpr std::uint32_t kTransferFlags =
    GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) |
    GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) |
    GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) |
    GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO);

class ConsoleInput final : public p3p3ds::input::InputSource {
public:
    p3p3ds::input::PadState sample(std::uint64_t) override { return pad; }
    bool trace_input=false;
#ifdef PSP_V788_HUD_TRACE
    psp::v788::TouchOmnitrix hud788_touch;
    bool hud788_touch_test=false;
#endif
    void load_replay(const char *path) {
#ifdef PSP_V788_HUD_TRACE
        if(auto*f=std::fopen(PSP_REPORT_ROOT "/v788-touch-test.flag","rb")){hud788_touch_test=true;std::fclose(f);}
#endif
        if(auto *flag=std::fopen(PSP_REPORT_ROOT "/input-trace.flag","rb")){
            trace_input=true;
            std::fclose(flag);
        }
        FILE *file=std::fopen(path,"rb");
        if(!file)return;
        std::string contents;
        std::array<char,1024> chunk{};
        while(const auto n=std::fread(chunk.data(),1,chunk.size(),file)) {
            if(contents.size()+n>65536u){std::fclose(file);throw std::runtime_error("Input replay exceeds 64 KiB");}
            contents.append(chunk.data(),n);
        }
        std::fclose(file);
        replay=std::make_unique<p3p3ds::input::InputScript>(p3p3ds::input::InputScript::parse(contents));
        if(auto *log=std::fopen(PSP_REPORT_ROOT "/input-report.txt","w")){
            std::fprintf(log,"replay-events=%zu\n",replay->event_count());std::fclose(log);
        }
    }
#ifdef PSP_V293_QA_LOG
    psp::v293::AppendLog input_log293;
    void close_trace293(){input_log293.close();}
#endif
    void poll(std::uint64_t frame=0) {
#ifdef PSP_V293_QA_LOG
        psp::v293::Scope poll293(psp::v293::InputPoll);
#endif
        hidScanInput();
        const u32 held = hidKeysHeld();
        using namespace p3p3ds::input::button;
        pad.buttons = 0;
        if (held & KEY_DUP) pad.buttons |= Up;
        if (held & KEY_DDOWN) pad.buttons |= Down;
        if (held & KEY_DLEFT) pad.buttons |= Left;
        if (held & KEY_DRIGHT) pad.buttons |= Right;
        if (held & KEY_START) pad.buttons |= Start;
        if (held & KEY_SELECT) pad.buttons |= Select;
        if (held & KEY_A) pad.buttons |= Cross;
        if (held & KEY_B) pad.buttons |= Circle;
        if (held & KEY_X) pad.buttons |= Triangle;
        if (held & KEY_Y) pad.buttons |= Square;
        if (held & KEY_L) pad.buttons |= LTrigger;
#if !POE_GE_DIAGNOSTIC_ORIENTATION
        if (held & KEY_R) pad.buttons |= RTrigger;
#endif
        circlePosition pos{};
        hidCircleRead(&pos);
        // Circle Pad reports approximately -156..156. Expand that full
        // physical range to PSP SceCtrlData's 0..255 range (128=center);
        // PSP Ly increases downwards, unlike the libctru Circle Pad Y axis.
        pad.analog_x = static_cast<std::uint8_t>(
            std::clamp(128 + (static_cast<int>(pos.dx) * 127) / 156, 0, 255));
        pad.analog_y = static_cast<std::uint8_t>(
            std::clamp(128 - (static_cast<int>(pos.dy) * 127) / 156, 0, 255));

#ifdef PSP_V788_HUD_TRACE
        {
            bool active788=hud788_touch_test;
#ifdef PSP_V789_HUD_ROUTER
            active788=active788||(psp::v789::enabled.load(std::memory_order_relaxed)&&psp::v789::visible.load(std::memory_order_relaxed));
#endif
            touchPosition tap788{};
            const bool down788=(held & KEY_TOUCH)!=0;
            if(down788&&active788)hidTouchRead(&tap788);
            pad.buttons|=hud788_touch.sample(frame,active788,down788,tap788.px,tap788.py);
        }
#endif
        const auto physical=pad;
        auto scripted=replay?replay->sample(frame):p3p3ds::input::PadState{};
        pressed=scripted.buttons & ~prior_script.buttons;
        prior_script=scripted;
        pad.buttons|=scripted.buttons;
        if(physical.analog_x==128 && physical.analog_y==128){pad.analog_x=scripted.analog_x;pad.analog_y=scripted.analog_y;}
        if((trace_input || replay) && !(pad==prior_pad)){
#ifdef PSP_V293_QA_LOG
            psp::v293::Scope trace293(psp::v293::InputTrace);
            if(psp::v293::buffer_input){
                if(auto* log=input_log293.open(PSP_REPORT_ROOT "/input-report.txt")){
                    if(std::fprintf(log,"frame=%llu buttons=%08lx physical=%08lx x=%u y=%u\n",(unsigned long long)frame,(unsigned long)pad.buttons,(unsigned long)physical.buttons,pad.analog_x,pad.analog_y)<0)++psp::v293::failures;
                    else ++psp::v293::input_rows;
                }else ++psp::v293::failures;
            }else
#endif
            if(auto *log=std::fopen(PSP_REPORT_ROOT "/input-report.txt","a")){
                std::fprintf(log,"frame=%llu buttons=%08lx physical=%08lx x=%u y=%u\n",(unsigned long long)frame,(unsigned long)pad.buttons,(unsigned long)physical.buttons,pad.analog_x,pad.analog_y);
                std::fclose(log);
            }
            prior_pad=pad;
        }
    }
    p3p3ds::input::PadState pad{}, prior_pad{}, prior_script{};
    std::uint32_t pressed{};
    std::unique_ptr<p3p3ds::input::InputScript> replay;
};

class NdspAudioOutput {
public:
    static constexpr std::size_t kChannelCount = 9u;
    static constexpr std::size_t kBufferCount = 16u;
    static constexpr std::size_t kFramesPerBuffer = 4096u;
    static constexpr std::size_t kCompactFramesPerBuffer = 2048u;
    static constexpr std::size_t kPendingCount = 32u;
#ifdef PSP_V442_AUDIO_FLUSH
    psp::v442::FlushPath flush442_;
    void configure_flush442() noexcept {
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v442-audio-flush.flag","rb")){
            const int c=std::fgetc(f);std::fclose(f);
            if(c=='D')flush442_.mode=psp::v442::Mode::Measure;
            else if(c=='P'){
                // Never expand an exheader or request a privileged kernel
                // change. Alternate cache flush is opt-in only, New 3DS HBL
                // under the existing Luma kernel extension. Otherwise measure
                // the original DSP service. Exact-zero check on every SVC.
                flush442_.mode=psp::v442::Mode::Process;
                bool model=false;s64 info=0;
                flush442_.permitted=envIsHomebrew()&&APT_CheckNew3DS(&model)==0&&model&&
                    svcGetSystemInfo(&info,0x20000,0)==1;
            }
        }
    }
    const psp::v442::FlushPath& flush442() const noexcept{return flush442_;}
#endif

    bool initialize() {
        const Result result=ndspInit();
        if (R_FAILED(result)) {
            std::printf("[NDSP] init failed: %08lX\n",static_cast<unsigned long>(result));
            return false;
        }
        initialized_ = true;
        // Optional time-domain retiming of already queued continuous original
        // PCM; no filling missing guest audio and no effect at unity speed.
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v481-audio-retime.flag","rb")){
            retime_enabled_=std::fgetc(f)=='P';std::fclose(f);
        }
        if(retime_enabled_)if(auto*f=std::fopen(PSP_REPORT_ROOT "/v819-audio-cadence.flag","rb")){
            cadence819_=std::fgetc(f)=='P';std::fclose(f);
        }
        if(retime_enabled_)if(auto*f=std::fopen(PSP_REPORT_ROOT "/v823-audio-search.flag","rb")){
            const int m=std::fgetc(f);std::fclose(f);
            if(m=='A')psp::v476::v823::mode=1u;else if(m=='P')psp::v476::v823::mode=2u;
            if(m=='B'||m=='A'||m=='P')psp::v476::v823::clock=[]()noexcept->std::uint64_t{return svcGetSystemTick();};
        }
        if(retime_enabled_&&psp::v476::v823::mode)if(auto*f=std::fopen(PSP_REPORT_ROOT "/v825-packed-sad.flag","rb")){
            const int m=std::fgetc(f);std::fclose(f);
            if(m=='A'&&psp::v476::v823::mode==1u)psp::v476::v825::mode=1u;
            if(m=='P'&&psp::v476::v823::mode==2u)psp::v476::v825::mode=2u;
        }
#ifdef PSP_V932_AUDIO_ORDER
        if(retime_enabled_&&psp::v476::v823::mode&&psp::v476::v825::mode)if(auto*f=std::fopen(PSP_REPORT_ROOT "/v932-search-order.flag","rb")){
            const int m=std::fgetc(f),strategy=std::fgetc(f);std::fclose(f);
            if((m=='A'||m=='P')&&strategy>='2'&&strategy<='4'){
                psp::v476::v932::mode=static_cast<unsigned>(strategy-'0');psp::v476::v932::audit=m=='A';
            }
        }
#endif
        if(retime_enabled_)try{retime_out_.reserve(psp::v476::Stretch::Grain*2u);}catch(const std::bad_alloc&){retime_enabled_=false;}
        // V473 optional exact PCM smaller slots. Chunks larger than 2048
        // are split by the existing cursor loop; no samples are resynthesized.
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v473-audio-compact.flag","rb")){
            auto mode=std::fgetc(f);std::fclose(f);
            if(mode=='P') frames_per_buffer_=kCompactFramesPerBuffer;
        }
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v480-audio-pool.flag","rb")){
            const auto c=std::fgetc(f);std::fclose(f);if(c=='P'||c=='A')pool_mode_=c;
        }
        const std::size_t sample_count = (pool_mode_=='P'?48u:kChannelCount*kBufferCount)*frames_per_buffer_*2u;
        samples_ = static_cast<std::int16_t *>(linearAlloc(sample_count * sizeof(std::int16_t)));
        if (!samples_) { shutdown(); return false; }
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);
        ndspSetMasterVol(1.0f);
        for (std::size_t channel = 0; channel < kChannelCount; ++channel) {
            ndspChnReset(static_cast<int>(channel));
            ndspChnSetFormat(static_cast<int>(channel), NDSP_FORMAT_STEREO_PCM16);
            ndspChnSetRate(static_cast<int>(channel), 44100.0f);
            ndspChnSetInterp(static_cast<int>(channel), NDSP_INTERP_LINEAR);
            float mix[12]{};
            mix[0] = mix[1] = 1.0f;
            ndspChnSetMix(static_cast<int>(channel), mix);
        }
#ifdef PSP_GE_V45
        LightEvent_Init(&queue_event_,RESET_ONESHOT);
#endif
        // Core 1 is available to an application after requesting an APT CPU
        // time slice. If either operation fails, keep the proven direct path.
        if (R_SUCCEEDED(APT_SetAppCpuTimeLimit(30u))) {
            apt_cpu_slice_enabled_=true;
            worker_ = threadCreate(&NdspAudioOutput::worker_entry,this,
                64u*1024u,0x30,1,false);
            worker_active_ = worker_ != nullptr;
            worker_started_ = worker_active_;
            if(!worker_active_) {
                APT_SetAppCpuTimeLimit(0u);
                apt_cpu_slice_enabled_=false;
            }
        }
        return true;
    }

    void enqueue(unsigned channel, std::uint64_t start_us,
                 const std::vector<std::int16_t> &stereo) {
        if (!initialized_ || !samples_ || stereo.empty() || channel >= kChannelCount) return;
        const std::uint64_t started = svcGetSystemTick();
        ++enqueue_calls_;
        if(pool_mode_)input_channels_mask_|=1u<<channel;
        if(retime_enabled_)original_input_frames_+=stereo.size()/2u;
        max_input_frames_[channel]=std::max(max_input_frames_[channel],static_cast<std::uint32_t>(stereo.size()/2u));
        if (!worker_active_) {
            submit(channel,stereo);
            enqueue_ticks_ += svcGetSystemTick() - started;
            return;
        }
        const std::size_t frames=stereo.size()/2u;
        bool wake=false;
        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            wake=queue_count_==0;
            if(queue_count_==kPendingCount) {
                ++queue_full_events_;
                dropped_frames_+=frames;
                enqueue_ticks_+=svcGetSystemTick()-started;
                return;
            }
            auto &slot=pending_[queue_tail_];
            slot.channel=channel;
            slot.start_us=start_us;slot.wall_ticks=started;
            slot.stereo=stereo;
            queue_tail_=(queue_tail_+1u)%kPendingCount;
            ++queue_count_;
            queue_high_water_=std::max<std::uint32_t>(queue_high_water_,queue_count_);
        }
#ifdef PSP_GE_V45
        if(wake)LightEvent_Signal(&queue_event_);
#endif
        enqueue_ticks_ += svcGetSystemTick() - started;
    }

#ifdef PSP_GE_V55
    std::atomic<unsigned> empty55[4]{};
#endif
    std::uint64_t audio_restarts() const noexcept {return audio_restarts_.load();}
    std::uint64_t cache_flush_failures() const noexcept {return cache_flush_failures_.load();}
    std::uint64_t dropped_frames() const noexcept { return dropped_frames_.load(); }
    std::uint64_t submitted_frames() const noexcept { return submitted_frames_.load(); }
    std::uint64_t enqueue_calls() const noexcept { return enqueue_calls_.load(); }
    std::string pool_stats()const {
        return "mode="+std::to_string(pool_mode_)+" pool_slots="+std::to_string(pool_mode_=='P'?48u:kChannelCount*kBufferCount)+
            " pool_peak="+std::to_string(audio_pool_.peak())+" full_peak="+std::to_string(full_pool_peak_)+
            " exhausted="+std::to_string(audio_pool_.exhausted())+" acquired="+std::to_string(audio_pool_.acquired())+
            " input_channels_mask="+std::to_string(input_channels_mask_);
    }
    std::string cadence819_stats()const{
        return "mode="+std::to_string(cadence819_)+" starts="+std::to_string(starts819_)+" observed="+std::to_string(observed819_)+" sustained="+std::to_string(sustained819_)+" deferred="+std::to_string(deferred819_);
    }
    std::string retime_stats() const {
        return "mode="+std::to_string(unsigned(retime_enabled_))+
            " original_input_frames="+std::to_string(original_input_frames_.load())+
            " retime_input_frames="+std::to_string(retime_input_frames_.load())+
            " retime_output_frames="+std::to_string(retime_output_frames_.load())+
            " retime_fallbacks="+std::to_string(retime_fallbacks_.load())+
            " retime_starts="+std::to_string(retime_starts_.load())+
            " retime_min_rate_q16="+std::to_string(retime_min_rate_.load())+" retime_backpressure_failures="+std::to_string(retime_backpressure_failures_.load());
    }
    std::size_t frames_per_buffer() const noexcept {return frames_per_buffer_;}
    std::uint32_t max_input_frames() const noexcept {return *std::max_element(max_input_frames_.begin(),max_input_frames_.end());}
    std::uint64_t queue_full_events() const noexcept { return queue_full_events_.load(); }
    std::uint64_t enqueue_ticks() const noexcept { return enqueue_ticks_.load(); }
    std::uint32_t peak_busy_buffers() const noexcept { return peak_busy_buffers_; }
    std::uint32_t pcm_queue_high_water() const noexcept { return queue_high_water_; }
    bool worker_active() const noexcept { return worker_started_; }
    std::uint64_t worker_ticks() const noexcept { return worker_ticks_.load(); }

    bool enable_copy342(){
#ifdef PSP_GE_V45
        if(!worker_active_||stopping_)return false;
        LightEvent_Init(&copy_done_event342_,RESET_ONESHOT);
        copy_enabled342_.store(true,std::memory_order_release);return true;
#else
        return false;
#endif
    }
    bool submit_copy342(void(*fn)(void*)noexcept,void* arg){
#ifdef PSP_GE_V45
        if(!copy_enabled342_.load(std::memory_order_acquire)||!worker_active_)return false;
        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            if(!copy_slot342_.submit({fn,arg},!stopping_&&queue_count_==0&&!audio_busy342_.load(std::memory_order_acquire)))return false;
        }
        LightEvent_Signal(&queue_event_);return true;
#else
        (void)fn;(void)arg;return false;
#endif
    }
    void wait_copy342(){
#ifdef PSP_GE_V45
        while(!copy_slot342_.done())LightEvent_Wait(&copy_done_event342_);
        std::lock_guard<std::mutex> lock(queue_mutex_);
        if(!copy_slot342_.retire())std::abort();
#endif
    }

    void stop_worker() {
        if(worker_active_) {
            {
                std::lock_guard<std::mutex> lock(queue_mutex_);
                stopping_=true;
            }
#ifdef PSP_GE_V45
            LightEvent_Signal(&queue_event_);
#endif
            threadJoin(worker_,U64_MAX);
            threadFree(worker_);
            worker_=nullptr;
            worker_active_=false;
        }
        if(apt_cpu_slice_enabled_) {
            APT_SetAppCpuTimeLimit(0u);
            apt_cpu_slice_enabled_=false;
        }
    }

    void shutdown() {
        stop_worker();
        if (initialized_) {
            for (std::size_t channel = 0; channel < kChannelCount; ++channel) {
                ndspChnWaveBufClear(static_cast<int>(channel));
                ndspChnReset(static_cast<int>(channel));
            }
        }
        if (samples_) linearFree(samples_);
        samples_ = nullptr;
        if (initialized_) ndspExit();
        initialized_ = false;
    }

    ~NdspAudioOutput() { shutdown(); }

private:
    struct PcmChunk {
        unsigned channel{};
        std::uint64_t start_us{};
        std::uint64_t wall_ticks{};
        std::vector<std::int16_t> stereo;
    };
    static void worker_entry(void *self) {
        static_cast<NdspAudioOutput *>(self)->worker_loop();
    }
    void worker_loop() {
#ifdef PSP_GE_V45
        PcmChunk chunk; // recycle allocations between producer slots and consumer
#endif
        for (;;) {
#ifndef PSP_GE_V45
            PcmChunk chunk;
#endif
            bool have=false;
            psp::v342::Work copy342{};
            {
                std::lock_guard<std::mutex> lock(queue_mutex_);
                if(queue_count_) {
#ifdef PSP_GE_V45
                    auto& slot=pending_[queue_head_];
                    chunk.channel=slot.channel;chunk.start_us=slot.start_us;chunk.wall_ticks=slot.wall_ticks;
                    chunk.stereo.clear();
                    chunk.stereo.swap(slot.stereo);
#else
                    chunk=std::move(pending_[queue_head_]);
                    pending_[queue_head_]=PcmChunk{};
#endif
                    queue_head_=(queue_head_+1u)%kPendingCount;
                    --queue_count_;
                    have=true;
                    if(copy_enabled342_.load(std::memory_order_acquire))audio_busy342_.store(true,std::memory_order_release);
                } else if(copy_enabled342_.load(std::memory_order_acquire)&&copy_slot342_.pending()){
                    copy342=copy_slot342_.take(false);
                } else if(stopping_) {
                    break;
                }
            }
            if(copy342){
                copy342.run(copy342.arg);
                copy_slot342_.complete();
#ifdef PSP_GE_V45
                LightEvent_Signal(&copy_done_event342_);
#endif
                continue;
            }
            if(!have) {
#ifdef PSP_GE_V45
                LightEvent_Wait(&queue_event_);
#else
                svcSleepThread(1000000);
#endif
                continue;
            }
            const auto started=svcGetSystemTick();
            if(retime_enabled_)retime_submit(chunk);else submit(chunk.channel,chunk.stereo);
            worker_ticks_+=svcGetSystemTick()-started;
            if(copy_enabled342_.load(std::memory_order_acquire))audio_busy342_.store(false,std::memory_order_release);
        }
        if(retime_enabled_)for(unsigned c=0;c<kChannelCount;++c)flush_retime(c);
    }
    unsigned active_audio_slots(unsigned channel) const noexcept {
        unsigned n=0;for(const auto& b:wave_[channel]){
            const auto status=b.status;if(status==NDSP_WBUF_QUEUED||status==NDSP_WBUF_PLAYING)++n;
        }return n;
    }
    bool wait_retimed_slot(unsigned channel) noexcept {
        // Retimed grains fit one compact NDSP buffer (<=1024 frames).
        // Only wait on this optional worker path, never on guest gameplay.
        for(unsigned i=0;i<64;++i){
            if(active_audio_slots(channel)<kBufferCount)return true;
            svcSleepThread(1000000LL);
        }
        ++retime_backpressure_failures_;return false;
    }
    void emit_retimed(unsigned channel, unsigned frames){
        if(!frames)return;
        wait_retimed_slot(channel);
        retime_out_.resize(std::size_t(frames)*2u);retime_output_frames_+=frames;
        submit(channel,retime_out_,true);
    }
    void flush_retime(unsigned channel){
        auto& s=retime_[channel];if(!s || !retime_active_[channel])return;
        s->end_interval();
        for(;;){
            retime_out_.resize(psp::v476::Stretch::Grain*2u);
            auto n=s->produce(retime_out_.data(),psp::v476::Stretch::Grain);
            if(!n)break;emit_retimed(channel,n);
        }
        for(;;){
            retime_out_.resize(psp::v476::Stretch::Grain*2u);
            auto n=s->drain_tail(retime_out_.data(),psp::v476::Stretch::Grain);
            if(!n)break;emit_retimed(channel,n);
        }
        s->reset();retime_active_[channel]=false;
    }
    void retime_submit(const PcmChunk& chunk){
        const unsigned c=chunk.channel;
        const auto frames=static_cast<unsigned>(chunk.stereo.size()/2u);
        constexpr std::uint64_t hz=268111856u;
        const auto ticks=chunk.wall_ticks;
        auto wall=(ticks/hz)*1000000u+(ticks%hz)*1000000u/hz;
        // The original replay revealed overproduction on 2048-frame media
        // packets. Preserve movie/dialogue sync: retime only short continuous
        // PCM streams (the observed gameplay SAS mixer uses 512 frames).
        if(frames>512u){
            flush_retime(c);pace_[c]={};slow_run_[c]=0;submit(c,chunk.stereo);return;
        }
        const auto result=pace_[c].observe(chunk.start_us,wall,frames);
        const auto busy=active_audio_slots(c);
        // Sustained starvation only, not transient normal-speed jitter.
        const bool cadence= cadence819_&&(c==5u||c==6u);
        if(cadence){
            ++observed819_;
            if(result.continuous&&result.rate<55706u){
                slow_run_[c]=std::min<unsigned>(slow_run_[c]+1u,16u);
                if(slow_run_[c]>=8u)++sustained819_;
            }else if(!result.continuous||result.rate>=63570u)slow_run_[c]=0;
            else if(slow_run_[c])--slow_run_[c];
        }else if(result.continuous && result.rate<55706u && busy<=1u)
            slow_run_[c]=std::min<unsigned>(slow_run_[c]+1u,16u);
        else slow_run_[c]=0;
        if(result.reset||!result.continuous||(result.rate>=63570u&&busy<=4u)){
            flush_retime(c);submit(c,chunk.stereo);return;
        }
        if(!retime_active_[c]){
            unsigned active=0;for(bool on:retime_active_)if(on)++active;
            if(active>=2u||slow_run_[c]<8u||(cadence&&busy>2u)){
                if(cadence&&slow_run_[c]>=8u&&busy>2u)++deferred819_;
                submit(c,chunk.stereo);return;
            }
            if(cadence)++starts819_;
            if(!retime_[c])retime_[c].reset(new(std::nothrow) psp::v476::Stretch());
            if(!retime_[c]){++retime_fallbacks_;submit(c,chunk.stereo);return;}
            retime_[c]->reset();retime_active_[c]=true;++retime_starts_;
        }
        auto& s=*retime_[c];
        // A full queue means the consumer already has enough audio. Stop
        // stretching new packets until the actual DSP queue drains.
        const auto effective_rate=busy>=6u?65536u:result.rate;
        s.set_rate(effective_rate);
        if(!s.push(chunk.stereo.data(),frames)){
            // A bounded queue cannot take this packet. Drain existing real
            // samples and pass the new original packet unchanged.
            ++retime_fallbacks_;flush_retime(c);submit(c,chunk.stereo);return;
        }
        retime_input_frames_+=frames;
        auto old=retime_min_rate_.load();if(effective_rate<old)retime_min_rate_.store(effective_rate);
        for(;;){
            retime_out_.resize(psp::v476::Stretch::Grain*2u);
            auto n=s.produce(retime_out_.data(),psp::v476::Stretch::Grain);
            if(!n)break;emit_retimed(c,n);
        }
    }
    void submit(unsigned channel,const std::vector<std::int16_t> &stereo,bool retimed=false) {
        const std::size_t frames=stereo.size()/2u;
        std::size_t cursor=0u;
#ifdef PSP_GE_V45
        unsigned busy_before=0;
        for(const auto& b:wave_[channel]) {
            const auto status=b.status;
            if(status==NDSP_WBUF_QUEUED||status==NDSP_WBUF_PLAYING){++busy_before;}
        }
#ifdef PSP_GE_V48
#ifdef PSP_GE_V53
        const auto now53=svcGetSystemTick();
        if(retimed && !retime_nominal_[channel]){
            retime_nominal_[channel]=true;rates_[channel]={};
            ndspChnSetRate(static_cast<int>(channel),44100.f);
        }else if(!retimed && retime_nominal_[channel])retime_nominal_[channel]=false;
#ifdef PSP_GE_V55
        if(!busy_before && submitted_channel_[channel]){
            const auto gap=now53-last53_[channel];
            const unsigned bin=gap<268111856ull/50?0:gap<268111856ull/20?1:gap<=268111856ull/4?2:3;
            empty55[bin].fetch_add(1,std::memory_order_relaxed);
        }
#endif
        if(!busy_before && now53-last53_[channel]>268111856ull/4){
            rates_[channel]={};
            ndspChnSetRate(static_cast<int>(channel),44100.f);
        } else
#endif
        if(!retimed && submitted_channel_[channel] && rates_[channel].update(busy_before))
            ndspChnSetRate(static_cast<int>(channel),rates_[channel].hz());
#ifdef PSP_GE_V53
        last53_[channel]=now53;
#endif
#endif
        // This counts restarts, not necessarily underruns (intentional pauses
        // also restart a channel). Correlate with guest speed and PCM delivery.
        if(submitted_channel_[channel] && !busy_before)++audio_restarts_;
#endif
        while(cursor<frames) {
            std::size_t slot=kBufferCount;
            for(std::size_t n=0;n<kBufferCount;++n) {
                const std::size_t candidate=(next_slot_[channel]+n)%kBufferCount;
                const auto status=wave_[channel][candidate].status;
                if(status==NDSP_WBUF_FREE||status==NDSP_WBUF_DONE){slot=candidate;break;}
            }
            if(slot==kBufferCount) {
                ++queue_full_events_;
                dropped_frames_+=frames-cursor;
                break;
            }
            const std::size_t count=std::min(frames_per_buffer_,frames-cursor);
            std::size_t sample_slot=channel*kBufferCount+slot;
            if(pool_mode_=='P'){
                const auto pooled=audio_pool_.acquire(static_cast<unsigned>(sample_slot),[&](unsigned descriptor){
                    const auto status=wave_[descriptor/kBufferCount][descriptor%kBufferCount].status;
                    return status==NDSP_WBUF_FREE||status==NDSP_WBUF_DONE;
                });
                if(pooled<0){++queue_full_events_;dropped_frames_+=frames-cursor;break;}
                sample_slot=static_cast<std::size_t>(pooled);
            }
            auto *destination=samples_+sample_slot*frames_per_buffer_*2u;
            std::memcpy(destination,stereo.data()+cursor*2u,
                count*2u*sizeof(std::int16_t));
#ifdef PSP_GE_V45
            // NDSP reads physical memory: WaveBufAdd only queues descriptors.
            // Flush precisely the bytes written before handing them to DSP.
#ifdef PSP_V442_AUDIO_FLUSH
            const auto flushed442=flush442_.run(reinterpret_cast<std::uintptr_t>(destination),
                static_cast<u32>(count*2u*sizeof(std::int16_t)),
                []{return svcGetSystemTick();},
                [](std::uintptr_t addr,u32 len){return DSP_FlushDataCache(reinterpret_cast<void*>(addr),len);},
                [](std::uintptr_t addr,u32 len){return svcFlushProcessDataCache(CUR_PROCESS_HANDLE,static_cast<u32>(addr),len);});
            if(R_FAILED(flushed442)) {
#else
            if(R_FAILED(DSP_FlushDataCache(destination,static_cast<u32>(count*2u*sizeof(std::int16_t))))) {
#endif
                ++cache_flush_failures_;dropped_frames_+=frames-cursor;break;
            }
            submitted_channel_[channel]=true;
#endif
            auto &buffer=wave_[channel][slot];
            buffer.data_pcm16=destination;
            buffer.nsamples=static_cast<u32>(count);
            buffer.looping=false;
            buffer.status=NDSP_WBUF_FREE;
            buffer.next=nullptr;
            ndspChnWaveBufAdd(static_cast<int>(channel),&buffer);
            submitted_frames_+=count;
            next_slot_[channel]=(slot+1u)%kBufferCount;
            cursor+=count;
        }
        std::uint32_t busy=0u;
        for(std::size_t n=0;n<kBufferCount;++n) {
            const auto status=wave_[channel][n].status;
            if(status==NDSP_WBUF_QUEUED||status==NDSP_WBUF_PLAYING)++busy;
        }
        peak_busy_buffers_=std::max(peak_busy_buffers_,busy);
        if(pool_mode_=='A'){
            unsigned total=0;for(const auto& ch:wave_)for(const auto& b:ch)
                if(b.status==NDSP_WBUF_QUEUED||b.status==NDSP_WBUF_PLAYING)++total;
            full_pool_peak_=std::max(full_pool_peak_,total);
        }
    }

#ifdef PSP_GE_V48
#ifdef PSP_GE_V53
    std::array<std::uint64_t,kChannelCount> last53_{};
#endif
    std::array<psp::v48::Rate,kChannelCount> rates_{};
#endif
    std::array<std::array<ndspWaveBuf,kBufferCount>,kChannelCount> wave_{};
    std::array<std::size_t,kChannelCount> next_slot_{};
    int pool_mode_{};unsigned full_pool_peak_{},input_channels_mask_{};
    psp::v480::SlotPool<48,kChannelCount*kBufferCount> audio_pool_;
    std::array<std::uint32_t,kChannelCount> max_input_frames_{};
    std::array<PcmChunk,kPendingCount> pending_{};
    bool retime_enabled_{};
    bool cadence819_{};
    std::uint64_t starts819_{},observed819_{},sustained819_{},deferred819_{};

    std::array<psp::v476::Pace,kChannelCount> pace_{};
    std::array<unsigned,kChannelCount> slow_run_{};
    std::array<std::unique_ptr<psp::v476::Stretch>,kChannelCount> retime_{};
    std::array<bool,kChannelCount> retime_active_{},retime_nominal_{};
    std::vector<std::int16_t> retime_out_;
    std::atomic<std::uint64_t> original_input_frames_{},retime_input_frames_{},retime_output_frames_{},retime_fallbacks_{},retime_starts_{};
    std::atomic<unsigned> retime_min_rate_{65536};
    std::atomic<std::uint64_t> retime_backpressure_failures_{};
    std::mutex queue_mutex_;
    psp::v342::Slot copy_slot342_;
    std::atomic<bool> copy_enabled342_{false},audio_busy342_{false};
#ifdef PSP_GE_V45
    LightEvent copy_done_event342_{};
#endif
#ifdef PSP_GE_V45
    LightEvent queue_event_{};
    std::array<bool,kChannelCount> submitted_channel_{};
#endif
    std::atomic<std::uint64_t> audio_restarts_{},cache_flush_failures_{};
    std::size_t queue_head_{},queue_tail_{},queue_count_{};
    std::uint32_t queue_high_water_{};
    Thread worker_{};
    std::int16_t *samples_{};
    std::size_t frames_per_buffer_=kFramesPerBuffer;
    std::atomic<std::uint64_t> dropped_frames_{};
    std::atomic<std::uint64_t> submitted_frames_{};
    std::atomic<std::uint64_t> enqueue_calls_{};
    std::atomic<std::uint64_t> queue_full_events_{};
    std::atomic<std::uint64_t> enqueue_ticks_{};
    std::atomic<std::uint64_t> worker_ticks_{};
    std::uint32_t peak_busy_buffers_{};
    bool initialized_{},worker_active_{},worker_started_{},stopping_{},apt_cpu_slice_enabled_{};
};
std::vector<std::uint8_t> read_source(const std::shared_ptr<const p3p3ds::vfs::Source> &source);

std::string find_iso() {
    std::error_code ec;
    const std::filesystem::path root(kRoot);
    if (!std::filesystem::exists(root, ec)) return {};
#ifdef PSP_RESOURCE_PACK_V8
#ifdef PSP_GE_V30
    const auto folder=root/"resources";
    if(std::filesystem::is_regular_file(folder/"PSP_GAME"/"SYSDIR"/"BOOT.BIN",ec) ||
       std::filesystem::is_regular_file(folder/"PSP_GAME"/"SYSDIR"/"EBOOT.BIN",ec)) return folder.string();
#endif
    const auto pack=root/"resources.pak";
    return std::filesystem::is_regular_file(pack,ec)?pack.string():std::string{};
#endif
#ifdef PSP_GENERIC_ISO_LAUNCHER
    std::vector<std::string> candidates;
#endif
    for (const auto &entry : std::filesystem::directory_iterator(root, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        auto ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (ext != ".iso") continue;
#ifdef PSP_GENERIC_ISO_LAUNCHER
        candidates.push_back(entry.path().string());
#else
        try {
            auto candidate = std::make_shared<p3p3ds::vfs::IsoFileSystem>(entry.path().string());
            const auto boot = read_source(candidate->open("PSP_GAME/SYSDIR/BOOT.BIN"));
            if (kExpectedBootSha256[0] != '\0' &&
                ben10::sha256_hex(boot) == kExpectedBootSha256) {
                return entry.path().string();
            }
        } catch (const std::exception &) {
            // Ignore unrelated, malformed or nonmatching ISO files and keep searching.
        }
#endif
    }
#ifdef PSP_GENERIC_ISO_LAUNCHER
    std::sort(candidates.begin(), candidates.end());
    if (candidates.size() == 1) return candidates.front();
    std::size_t selected = 0, shown = candidates.size();
    while (!candidates.empty() && aptMainLoop()) {
        if (shown != selected) {
            consoleClear();
            std::printf("PSP ISO Launcher\nSelect an ISO:\n\n");
            const auto first = (selected / 10u) * 10u;
            for (auto n = first; n < candidates.size() && n < first + 10u; ++n)
                std::printf("%c %.36s\n", n == selected ? '>' : ' ',
                    std::filesystem::path(candidates[n]).filename().string().c_str());
            std::printf("\nD-pad: select  A: boot  B: exit\n");
            shown = selected;
        }
        hidScanInput();
        const auto keys = hidKeysDown();
        if (keys & KEY_A) return candidates[selected];
        if (keys & KEY_B) return {};
        if (keys & KEY_DUP) selected = (selected + candidates.size() - 1u) % candidates.size();
        if (keys & KEY_DDOWN) selected = (selected + 1u) % candidates.size();
        gspWaitForVBlank();
    }
#endif
    return {};
}

std::uint32_t read_le32(const std::vector<std::uint8_t> &data, std::size_t offset) {
    if (offset > data.size() || data.size() - offset < 4u)
        throw std::runtime_error("Truncated PARAM.SFO integer field.");
    return static_cast<std::uint32_t>(data[offset]) |
        (static_cast<std::uint32_t>(data[offset + 1u]) << 8u) |
        (static_cast<std::uint32_t>(data[offset + 2u]) << 16u) |
        (static_cast<std::uint32_t>(data[offset + 3u]) << 24u);
}

void validate_disc_id(const std::shared_ptr<p3p3ds::vfs::IsoFileSystem> &iso) {
    const auto source = iso->open("PSP_GAME/PARAM.SFO");
    const auto data = read_source(source);
    if (data.size() < 20u || data[0] != 0u || data[1] != 'P' ||
        data[2] != 'S' || data[3] != 'F')
        throw std::runtime_error("PARAM.SFO is missing or malformed.");
    const std::uint32_t key_table = read_le32(data, 8u);
    const std::uint32_t value_table = read_le32(data, 12u);
    const std::uint32_t count = read_le32(data, 16u);
    if (count > 4096u || 20u + static_cast<std::uint64_t>(count) * 16u > data.size() ||
        key_table >= data.size() || value_table > data.size())
        throw std::runtime_error("PARAM.SFO table offsets are invalid.");
    std::string disc_id;
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::size_t entry = 20u + static_cast<std::size_t>(i) * 16u;
        const std::uint16_t key_offset = static_cast<std::uint16_t>(data[entry]) |
            static_cast<std::uint16_t>(data[entry + 1u] << 8u);
        const std::uint32_t value_size = read_le32(data, entry + 4u);
        const std::uint32_t value_offset = read_le32(data, entry + 12u);
        const std::size_t key_at = static_cast<std::size_t>(key_table) + key_offset;
        if (key_at >= data.size() || key_at >= value_table) continue;
        std::size_t key_end = key_at;
        while (key_end < value_table && data[key_end] != 0u) ++key_end;
        if (key_end == value_table) continue;
        const std::string key(reinterpret_cast<const char *>(data.data() + key_at), key_end - key_at);
        if (key != "DISC_ID") continue;
        const std::size_t value_at = static_cast<std::size_t>(value_table) + value_offset;
        if (value_at > data.size() || value_size > data.size() - value_at)
            throw std::runtime_error("PARAM.SFO DISC_ID value is out of bounds.");
        const auto end = std::find(data.begin() + static_cast<std::ptrdiff_t>(value_at),
                                   data.begin() + static_cast<std::ptrdiff_t>(value_at + value_size), 0u);
        disc_id.assign(reinterpret_cast<const char *>(data.data() + value_at),
                       static_cast<std::size_t>(end - (data.begin() + static_cast<std::ptrdiff_t>(value_at))));
        break;
    }
    disc_id.erase(std::remove(disc_id.begin(), disc_id.end(), '-'), disc_id.end());
    std::transform(disc_id.begin(), disc_id.end(), disc_id.begin(),
        [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    if (disc_id != "ULUS10307")
        throw std::runtime_error("Wrong ISO: expected DISC_ID ULUS-10307, found " +
                                 (disc_id.empty() ? std::string("<missing>") : disc_id) + ".");
}

std::vector<std::uint8_t> read_source(const std::shared_ptr<const p3p3ds::vfs::Source> &source) {
    if (!source || source->size() == 0u || source->size() > 64u * 1024u * 1024u)
        throw std::runtime_error("BOOT.BIN is missing or exceeds the 64 MiB safety limit.");
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(source->size()));
    if (source->read(0, bytes.data(), bytes.size()) != bytes.size())
        throw std::runtime_error("Could not read complete BOOT.BIN from the ISO.");
    return bytes;
}

void write_boot_report(const char *stage, const char *detail,
                       const ben10::PspGeC3DStartupContext *ge = nullptr) {
#ifdef PSP_V293_QA_LOG
    // V352: avoid simultaneous append handles for one SD report.
    if(psp::v293::buffer_report)psp::v293::report_log.close();
#endif
    std::filesystem::create_directories(std::string(kRoot));
    if (FILE *file = std::fopen(PSP_REPORT_ROOT "/boot-report.txt", "a")) {
        std::fprintf(file, "stage=%s\ndetail=%s\n", stage, detail ? detail : "");
        if (ge) ben10::psp_ge_c3d_write_calibration_report(file, *ge);
        std::fclose(file);
    }
}

// Keep gameplay samples in a bounded ring. Boot checkpoints remain on disk.
#ifdef PSP_GENERIC_ISO_LAUNCHER
static std::array<std::string,120> perf_report_ring;
static std::size_t perf_report_head=0, perf_report_count=0;
static bool perf_report_live=false;
void record_perf_report(std::string detail) {
    if(perf_report_live){
#ifdef PSP_V293_QA_LOG
        psp::v293::Scope report293(psp::v293::ReportWrite);
        if(psp::v293::buffer_report){
            if(auto* f=psp::v293::report_log.open(PSP_REPORT_ROOT "/boot-report.txt")){
                if(std::fprintf(f,"stage=guest-vblank\ndetail=%s\n",detail.c_str())<0)++psp::v293::failures;
                else ++psp::v293::report_rows;
                psp::v293::report_log.flush(); // same live QA visibility
            }else ++psp::v293::failures;
            return;
        }
#endif
        write_boot_report("guest-vblank",detail.c_str());return;
    }
    perf_report_ring[perf_report_head]=std::move(detail);
    perf_report_head=(perf_report_head+1)%perf_report_ring.size();
    perf_report_count=std::min(perf_report_count+1,perf_report_ring.size());
}
void flush_perf_reports() {
    if (!perf_report_count) return;
    if (FILE *file=std::fopen(PSP_REPORT_ROOT "/boot-report.txt","a")) {
        const auto first=(perf_report_head+perf_report_ring.size()-perf_report_count)%perf_report_ring.size();
        for(std::size_t i=0;i<perf_report_count;++i) {
            const auto &sample=perf_report_ring[(first+i)%perf_report_ring.size()];
            std::fprintf(file,"stage=guest-vblank\ndetail=%s\n",sample.c_str());
        }
        std::fclose(file);
        perf_report_count=0;
    }
}
#endif

void reset_boot_report() {
    std::filesystem::create_directories(std::string(kRoot));
    if (FILE *file = std::fopen(PSP_REPORT_ROOT "/boot-report.txt", "w")) {
        std::fprintf(file, "BEN10 PSP2CTR BOOT DIAGNOSTICS\n");
        std::fclose(file);
    }
}

template <typename Relocation>
void write_boot_import_report(
    const std::string &iso_path, const std::string &boot_sha256,
    std::uint32_t entry, std::uint32_t gp, const Relocation &relocation,
    std::size_t aot_function_count,
    const std::vector<std::tuple<std::string, std::uint32_t, std::uint32_t>> &imports) {
    if (FILE *file = std::fopen(PSP_REPORT_ROOT "/boot-report.txt", "a")) {
        std::fprintf(file,
            "\n[guest-image]\niso=%s\nboot_sha256=%s\nentry=0x%08lX\ngp=0x%08lX\n"
            "relocations_total=%lu\nrelocations_r_mips_32=%lu\nrelocations_r_mips_26=%lu\n"
            "relocations_r_mips_hi16=%lu\nrelocations_r_mips_lo16=%lu\n"
            "relocations_unsupported=%lu\nrelocations_invalid=%lu\n"
            "aot_function_count=%lu\nstatic_import_count=%lu\n",
            iso_path.c_str(), boot_sha256.c_str(),
            static_cast<unsigned long>(entry), static_cast<unsigned long>(gp),
            static_cast<unsigned long>(relocation.total),
            static_cast<unsigned long>(relocation.r_mips_32),
            static_cast<unsigned long>(relocation.r_mips_26),
            static_cast<unsigned long>(relocation.r_mips_hi16),
            static_cast<unsigned long>(relocation.r_mips_lo16),
            static_cast<unsigned long>(relocation.unsupported),
            static_cast<unsigned long>(relocation.invalid),
            static_cast<unsigned long>(aot_function_count),
            static_cast<unsigned long>(imports.size()));
        for (const auto &item : imports) {
            std::fprintf(file, "import=%s nid=0x%08lX stub=0x%08lX\n",
                std::get<0>(item).c_str(),
                static_cast<unsigned long>(std::get<1>(item)),
                static_cast<unsigned long>(std::get<2>(item)));
        }
        std::fclose(file);
    }
}

void write_runtime_event_report(const psprecomp::Runtime &runtime) {
    if (FILE *file = std::fopen(PSP_REPORT_ROOT "/boot-report.txt", "a")) {
        std::fprintf(file, "\n[runtime-events] count=%lu\n",
            static_cast<unsigned long>(runtime.events.size()));
        for (const auto &event : runtime.events) {
            if (event.type != "hle_hit" && event.type != "missing_hle" &&
                event.type != "allegrex_break" && event.type != "unsupported_instruction" &&
                event.type != "stop")
                continue;
            std::fprintf(file, "event=%s pc=0x%08lX thread=%ld detail=%s",
                event.type.c_str(), static_cast<unsigned long>(event.pc),
                static_cast<long>(event.thread), event.detail.c_str());
            for (const auto &[key, value] : event.fields)
                std::fprintf(file, " %s=0x%llX", key.c_str(),
                    static_cast<unsigned long long>(value));
            std::fputc('\n', file);
        }
        std::fclose(file);
    }
}

void write_pica_submission_report(const PoeGeC3DRenderer &renderer) {
    if (FILE *file = std::fopen(PSP_REPORT_ROOT "/boot-report.txt", "a")) {
        std::fprintf(file,
            "\n[pica200-submission]\ndraw_calls=%llu\nvertices_submitted=%llu\n"
            "triangles_submitted=%llu\ninvalid_triangle_batches=%llu\n",
            static_cast<unsigned long long>(renderer.pica_draw_calls),
            static_cast<unsigned long long>(renderer.pica_vertices_submitted),
            static_cast<unsigned long long>(renderer.pica_vertices_submitted / 3u),
            static_cast<unsigned long long>(renderer.pica_invalid_triangle_batches));
        {
            const double ms = 1000.0 / 268111856.0; /* ARM11 system tick frequency */
            std::fprintf(file,
                "[renderer-profile]\ntilt_mode=%d\nvbo_overflow_triangles=%llu\nframes_presented=%llu\n"
                "convert_ms=%.1f\nstate_ms=%.1f\nflush_ms=%.1f\nend_frame_ms=%.1f\n",
                renderer.tilt_mode,
                static_cast<unsigned long long>(renderer.vbo_overflow_triangles),
                static_cast<unsigned long long>(renderer.prof_frames),
                renderer.prof_convert_ticks * ms, renderer.prof_state_ticks * ms,
                renderer.prof_flush_ticks * ms, renderer.prof_end_frame_ticks * ms);
        }
        std::fprintf(file,"[ge-vertex-ranges]\nvertices=%llu valid=%d\n",
            static_cast<unsigned long long>(renderer.ge_vertices_converted),renderer.ge_range_valid);
        if(renderer.ge_range_valid) {
            std::fprintf(file,"ndc_min=%.6f,%.6f,%.6f\nndc_max=%.6f,%.6f,%.6f\n",
                renderer.ge_ndc_min[0],renderer.ge_ndc_min[1],renderer.ge_ndc_min[2],
                renderer.ge_ndc_max[0],renderer.ge_ndc_max[1],renderer.ge_ndc_max[2]);
            std::fprintf(file,"screen_min=%.3f,%.3f,%.3f\nscreen_max=%.3f,%.3f,%.3f\n",
                renderer.ge_screen_min[0],renderer.ge_screen_min[1],renderer.ge_screen_min[2],
                renderer.ge_screen_max[0],renderer.ge_screen_max[1],renderer.ge_screen_max[2]);
            std::fprintf(file,"uv_min=%.6f,%.6f\nuv_max=%.6f,%.6f\n",
                renderer.ge_uv_min[0],renderer.ge_uv_min[1],renderer.ge_uv_max[0],renderer.ge_uv_max[1]);
            std::fprintf(file,"color_min=%u,%u,%u,%u\ncolor_max=%u,%u,%u,%u\n",
                renderer.ge_color_min[0],renderer.ge_color_min[1],renderer.ge_color_min[2],renderer.ge_color_min[3],
                renderer.ge_color_max[0],renderer.ge_color_max[1],renderer.ge_color_max[2],renderer.ge_color_max[3]);
        }
        std::fclose(file);
    }
}

void wait_for_exit(const char *message) {
    std::printf("\n%s\n\nPress START to exit.\n", message);
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        gspWaitForVBlank();
    }
}
}

// Experimental affinity probe. Only public libctru APIs; no kernel patches.
static void report_new3ds_cpu_profile() {
    bool is_new = false;
    const Result model_result = APT_CheckNew3DS(&is_new);
    const Result cpu_limit = APT_SetAppCpuTimeLimit(30u);
    const auto raw_main_core=svcGetProcessorID();
    const std::string model = "new3ds=" + std::to_string(R_SUCCEEDED(model_result) && is_new) +
        " model_result=" + std::to_string(static_cast<u32>(model_result)) +
        " cpu_limit_result=" + std::to_string(static_cast<u32>(cpu_limit)) +
        " main_core=" + std::to_string(checked_core(raw_main_core)) +
        " main_core_raw=" + std::to_string(raw_main_core);
    write_boot_report("new3ds-platform", model.c_str());
    if(R_SUCCEEDED(model_result) && is_new) {
        // Relative CPU throughput probe, not a direct MHz measurement.
        auto measure=[]() {
            volatile std::uint32_t value=0x12345678u;
            const auto start=svcGetSystemTick();
            for(unsigned i=0;i<250000u;++i) value=value*1664525u+1013904223u;
            return svcGetSystemTick()-start;
        };
        osSetSpeedupEnable(false);
        svcSleepThread(10000000LL);
        const auto base=measure();
        osSetSpeedupEnable(true);
        svcSleepThread(10000000LL);
        const auto fast=measure();
        const std::string clocks="baseline_ticks="+std::to_string(base)+
            " boost_ticks="+std::to_string(fast)+
            " throughput_ratio_x100="+std::to_string(fast?base*100u/fast:0u);
        write_boot_report("new3ds-clock-probe",clocks.c_str());
    }
    struct Probe { std::atomic<int> raw{-1}, ideal{-1}; };
    static Probe samples[3];
    for (int core = 0; core < 3; ++core) {
        if (core == 2 && !is_new) continue;
        if (core == 1 && R_FAILED(cpu_limit)) continue;
        samples[core].raw.store(-1);
        samples[core].ideal.store(-1);
        Thread t = threadCreate([](void *p) {
            auto &sample=*static_cast<Probe *>(p);
            sample.raw.store(svcGetProcessorID());
            s32 ideal=-1;
            if(R_SUCCEEDED(svcGetThreadIdealProcessor(&ideal,CUR_THREAD_HANDLE)))
                sample.ideal.store(checked_core(ideal));
        }, &samples[core], 16u * 1024u, 0x30, core, false);
        bool joined = false;
        if (t) {
            joined = R_SUCCEEDED(threadJoin(t, 500000000ULL));
            if (joined) threadFree(t);
        }
        const std::string detail = "requested=" + std::to_string(core) +
            " created=" + std::to_string(t != nullptr) +
            " joined=" + std::to_string(joined) +
            " actual=" + std::to_string(checked_core(samples[core].raw.load())) +
            " actual_raw=" + std::to_string(samples[core].raw.load()) +
            " ideal=" + std::to_string(samples[core].ideal.load());
        write_boot_report("new3ds-core-probe", detail.c_str());
    }
    // Core 3 is intentionally not requested: unavailable to a normal app.
    // Keep the CPU budget for the existing audio worker.
}

int main() {
#ifdef PSP_V95_GE_HAZARD
    psp::v95::activate();
#endif
    osSetSpeedupEnable(true);
    gfxInitDefault();
#ifdef PSP_V789_HUD_ROUTER
    bool hud789_requested=false;
    if(auto*f=std::fopen(PSP_REPORT_ROOT "/v789-hud.flag","rb")){
        std::fclose(f);
        if(auto*rules=std::fopen(PSP_REPORT_ROOT "/hud-layout-v789.txt","rb")){std::fclose(rules);hud789_requested=true;}
    }
    if(!hud789_requested)consoleInit(GFX_BOTTOM,nullptr);
#else
    consoleInit(GFX_BOTTOM, nullptr);
#endif
    reset_boot_report();
#ifdef PSP_V446_GPU_FLUSH
    if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v446-gpu-flush.flag","rb")){
        const int c=std::fgetc(f);std::fclose(f);
        bool permitted=false;
        if(c=='P'){bool model=false;s64 info=0;permitted=envIsHomebrew()&&APT_CheckNew3DS(&model)==0&&model&&svcGetSystemInfo(&info,0x20000,0)==1;}
        if(c=='P'||c=='D')psp::v446::configure(c=='P'?psp::v442::Mode::Process:psp::v442::Mode::Measure,permitted);
    }
#endif
#ifdef PSP_V81_EXTENDED_HEAP
    write_boot_report("v81-heap-profile",("budget="+std::to_string(v81_budget)+
        " app_cap="+std::to_string(v81_app_cap)+" linear_cap="+std::to_string(v81_linear_cap)+
        " app_allocated="+std::to_string(__ctru_heap_size)+" linear_allocated="+std::to_string(__ctru_linear_heap_size)).c_str());
#endif
#ifdef PSP_GE_V41
    write_boot_report("build-identity", "version=" PSP_BUILD_VERSION " commit=" PSP_BUILD_COMMIT);
#endif
#ifdef PSP_GE_V45
    write_boot_report("v45-runtime", "Event-driven recycled PCM queue; explicit DSP cache flush; exact GE register runs; two-way AOT dispatch.");
#endif
    write_boot_report("native-build", "Runner compiled with the PSPRecomp module-info discovery/GP-zero compatibility patch enabled.");
    write_boot_report("startup", "CIA/3DSX process entered main(); initializing native services.");
#ifdef PSP_V447_COMBINED
    write_boot_report("v447-combined","Independent V441 immutable snapshot, V423/424 mixer and V445 original owner pack; runtime flags individually gate each");
#endif
#ifdef PSP_GENERIC_ISO_LAUNCHER
    report_new3ds_cpu_profile();
#endif
#ifdef PSP_GENERIC_ISO_LAUNCHER
#ifdef PSP_GENERIC_AOT
#ifdef PSP_GE_V55
    std::printf(PSP_BUILD_VERSION " | New 3DS | ARM11 AOT\n");
#elif defined(PSP_GE_V54)
    std::printf("V54 | New 3DS | ARM11 AOT\n");
#elif defined(PSP_GE_V53)
    std::printf("V53 | New 3DS | ARM11 AOT\n");
#elif defined(PSP_GE_V50)
    std::printf("V50 | New 3DS | ARM11 AOT\n");
#elif defined(PSP_GE_V49)
    std::printf("V49 | New 3DS | ARM11 AOT\n");
#elif defined(PSP_GE_V48)
    std::printf("V48 | New 3DS | ARM11 AOT\n");
#elif defined(PSP_GE_V47)
    std::printf("V47 | New 3DS | ARM11 AOT\n");
#elif defined(PSP_GE_V46)
    std::printf("V46 | New 3DS | ARM11 AOT\n");
#endif
    std::printf("PSP ISO Launcher - native ARM11 AOT\n");
#else
    std::printf("PSP ISO Launcher - Allegrex interpreter\n");
#endif
    std::printf("Place your PSP ISO in %s\n\n", kRoot);
#else
    std::printf("BEN 10 PSP2CTR — native runtime\n");
    std::printf("Place your ULUS10307 ISO in %s\n\n", kRoot);
#endif

    bool direct_gpu=false;
#if defined(PSP_GE_V30) && defined(PSP_GENERIC_AOT_PICA200)
    direct_gpu=true;
    if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v30-reference.flag","rb")) {
        std::fclose(flag);direct_gpu=false;
    }
#endif
    PoeGeC3DRenderer renderer{};
    C3D_RenderTarget *target=nullptr;
#if !defined(PSP_GENERIC_ISO_LAUNCHER) || defined(PSP_GENERIC_AOT_PICA200)
    if (!direct_gpu) {
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
        wait_for_exit("Citro3D initialization failed.");
        gfxExit();
        return 1;
    }
    target = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    if (!target) {
        wait_for_exit("Could not create the top-screen render target.");
        C3D_Fini(); gfxExit(); return 1;
    }
    C3D_RenderTargetSetOutput(target, GFX_TOP, GFX_LEFT, kTransferFlags);

#ifdef PSP_GENERIC_ISO_LAUNCHER
    constexpr std::size_t max_native_vertices=16384u;
#else
    constexpr std::size_t max_native_vertices=65536u;
#endif
    if (!poe_ge_c3d_init(&renderer, max_native_vertices)) {
        wait_for_exit("Could not initialize the Ben 10 PICA200 renderer.");
        C3D_RenderTargetDelete(target); C3D_Fini(); gfxExit(); return 1;
    }
    }
#else
    write_boot_report("graphics-memory-mode", "EDRAM scanout only: no Citro3D render target, shader, VBO or texture cache allocated.");
#ifdef PSP_GPU_FIRST_V5
    write_boot_report("ge-v5-profile", "Shared geometry; safe no-effect elimination; authoritative software EDRAM retained.");
#endif
#ifdef PSP_FAST_GRAPHICS
    write_boot_report("graphics-performance-profile", "Opaque 3D 2x2 shading; full coverage/depth, RGB fast path, 30 FPS target (not a guaranteed rate).");
#endif
#endif
    ben10::PspGeC3DStartupContext ge_context{};
    ge_context.renderer = target ? &renderer : nullptr;
    ge_context.target_width = 400;
    ge_context.target_height = 240;
    ge_context.depth_test = 1;
    ge_context.ge_worker_hooks.start = [](void (*entry)(void *), void *arg) {
#if BEN10_GE_WORKER_MODE == 0
        (void)entry; (void)arg;
        write_boot_report("ge-worker-disabled", "BEN10_GE_WORKER_MODE=0: using the synchronous GE path.");
        return false;
#else
        bool is_new=false;
        if(R_FAILED(APT_CheckNew3DS(&is_new)) || !is_new) {
            write_boot_report("ge-worker-fallback-sync", "New3DS not confirmed; core 2 not requested.");
            return false;
        }
        g_ge_worker_core_raw.store(-1);
        g_ge_worker_ideal.store(-1);
        g_ge_launch.on_started = [] {
            g_ge_worker_core_raw.store(svcGetProcessorID());
            s32 ideal=-1;
            if(R_SUCCEEDED(svcGetThreadIdealProcessor(&ideal,CUR_THREAD_HANDLE)))
                g_ge_worker_ideal.store(checked_core(ideal));
        };
        g_ge_launch.entry = entry;
        g_ge_launch.arg = arg;
        g_ge_launch.state.store(ben10::GeWorkerLaunch::kPending);
        write_boot_report("ge-worker-create", "Creating the GE worker thread on core 2.");
        Ctr3dsThreadPlatform platform;
        void *handle = nullptr;
        switch (ben10::start_ge_worker(platform, &g_ge_launch, handle, 500u)) {
        case ben10::GeWorkerStart::Running:
            g_ge_worker_thread = static_cast<Thread>(handle);
            g_ge_worker_started = true;
            write_boot_report("ge-worker-started", "GE worker scheduled; requested core 2, actual affinity recorded separately.");
            return true;
        case ben10::GeWorkerStart::CreateFailed:
            write_boot_report("ge-worker-fallback-sync", "Core 2 thread creation failed; using the synchronous GE path.");
            return false;
        case ben10::GeWorkerStart::NeverScheduled:
            write_boot_report("ge-worker-fallback-sync", "Core 2 thread was created but did not run within 500 ms; using the synchronous GE path.");
            return false;
        }
        return false;
#endif
    };
    ge_context.ge_worker_hooks.join = [] {
        if(g_ge_worker_thread) {
            threadJoin(g_ge_worker_thread,U64_MAX);
            threadFree(g_ge_worker_thread);
            g_ge_worker_thread=nullptr;
            g_ge_worker_started=false;
        }
    };
    ge_context.ge_worker_hooks.pause = [] { svcSleepThread(1000000LL); };
    ge_context.ge_worker_hooks.clock = [] { return svcGetSystemTick(); };
#if defined(PSP_GENERIC_ISO_LAUNCHER) && BEN10_GE_WORKER_MODE != 0
    // Hardware core-affinity probes pass, but worker construction can hang
    // before the readiness handshake. Keep the synchronous renderer usable
    // even in worker-capable builds; explicitly opt in for isolated testing.
    if (FILE *opt_in = std::fopen(PSP_REPORT_ROOT "/ge-worker-enable.flag", "rb")) {
        std::fclose(opt_in);
        write_boot_report("ge-worker-opt-in", "Experimental core 2 worker explicitly enabled.");
    } else {
        ge_context.ge_worker_hooks.start = {};
        write_boot_report("ge-worker-safe-boot", "Core 2 worker disabled for hardware startup validation; synchronous PICA200 and ISO cache remain enabled.");
        std::printf("[GE] Safe boot: synchronous renderer\n");
    }
#endif

    try {
#ifdef PSP_GENERIC_ISO_LAUNCHER
        write_boot_report("sd-scan", "Searching for user-supplied PSP ISO.");
        const std::string iso_path = find_iso();
        if (iso_path.empty()) throw std::runtime_error("No input selected. Place resources/ (V30), resources.pak (V8+), or the ISO (legacy) in sdmc:/3ds/psp-iso/.");
        write_boot_report("iso-found", iso_path.c_str());
        std::shared_ptr<p3p3ds::vfs::IsoFileSystem> iso;
        std::shared_ptr<p3p3ds::vfs::FileSystem> disc;
#ifdef PSP_GE_V39
        std::shared_ptr<ben10::v30::LooseDisc> loose39;
#endif
#ifdef PSP_GE_V30
        if(std::filesystem::is_directory(iso_path)) {
            auto loose=std::make_shared<ben10::v30::LooseDisc>(iso_path);
            disc=loose;
#ifdef PSP_GE_V39
            loose39=std::move(loose);
#endif
            write_boot_report("v30-resources","Loose immutable PSP resource directory; precomputed index, no directory scans.");
        } else
#endif
        { iso=std::make_shared<p3p3ds::vfs::IsoFileSystem>(iso_path);disc=iso; }
        std::vector<std::uint8_t> boot_bytes;
        std::string boot_path;
        for (const char *path : {"PSP_GAME/SYSDIR/BOOT.BIN", "PSP_GAME/SYSDIR/EBOOT.BIN"}) {
            auto source = disc->open(path);
            if (!source || source->size() < 4u) continue;
            std::uint8_t magic[4]{};
            if (source->read(0, magic, sizeof(magic)) != sizeof(magic)) continue;
            if (std::memcmp(magic, "\x7f" "ELF", 4) != 0) continue;
            boot_bytes = read_source(source);
            boot_path = path;
            break;
        }
        if (boot_path.empty()) throw std::runtime_error("No plaintext ELF/PRX boot executable in ISO. Encrypted executables are unsupported.");
        write_boot_report("boot-elf-found", boot_path.c_str());
        const auto runtime_boot_sha256 = ben10::sha256_hex(boot_bytes);
#ifdef PSP_GENERIC_AOT
        if (runtime_boot_sha256 != kExpectedBootSha256)
            throw std::runtime_error("Selected ISO does not match this AOT build's boot ELF SHA-256.");
        write_boot_report("boot-hash-valid", "ISO matches locally recompiled executable.");
#endif
#ifdef PSP_ISO_PLAN_V6
        if(iso) {
#ifdef PSP_GENERIC_AOT
        iso->configure_iso_plan(kIsoPlanBlocks,kIsoPlanCount,kIsoPlanSize);
#else
        iso->configure_iso_plan(nullptr,0,iso->iso_image_size());
#endif
        const auto plan_detail=std::string("blocks=")+std::to_string(iso->iso_plan_count())+
            " (lazy demand, original ISO bytes)";
        write_boot_report("iso-plan-v6",plan_detail.c_str());
        }
#endif
        auto elf = psprecomp::Elf32Image::from_bytes(std::move(boot_bytes), boot_path);
#else
        write_boot_report("sd-scan", "Searching sdmc:/3ds/ben10/ for a .iso whose BOOT.BIN SHA-256 matches this build.");
        const std::string iso_path = find_iso();
        if (iso_path.empty()) throw std::runtime_error(
            "No matching ISO found. Copy the exact ULUS10307 ISO used by the Builder into "
            "sdmc:/3ds/ben10/. The runner searches all .iso files there and matches BOOT.BIN SHA-256.");
        write_boot_report("iso-found", iso_path.c_str());
        auto iso = std::make_shared<p3p3ds::vfs::IsoFileSystem>(iso_path);
        validate_disc_id(iso);
        write_boot_report("disc-id-valid", "PARAM.SFO DISC_ID is ULUS10307.");
        const auto boot_source = iso->open("PSP_GAME/SYSDIR/BOOT.BIN");
        const auto boot_bytes = read_source(boot_source);
        const std::string runtime_boot_sha256 = ben10::sha256_hex(boot_bytes);
        write_boot_report("boot-hash-read", runtime_boot_sha256.c_str());
        if (runtime_boot_sha256 != kExpectedBootSha256) {
            throw std::runtime_error(
                "BOOT.BIN SHA-256 mismatch: this 3DSX was recompiled from a different ISO. "
                "Expected " + std::string(kExpectedBootSha256) + ", found " + runtime_boot_sha256 + ".");
        }
        write_boot_report("boot-hash-valid", "Runtime ISO matches the BOOT.BIN used to generate AOT.");
        auto elf = psprecomp::Elf32Image::from_bytes(boot_bytes, "PSP_GAME/SYSDIR/BOOT.BIN");
        if (!elf.is_psp_prx()) throw std::runtime_error("BOOT.BIN is not an ELF32 PSP PRX (type 0xFFA0).");
#endif
        const std::uint32_t entry = elf.runtime_entry(kLoadBase);

        write_boot_report("runtime-create-start", "Allocating PSP runtime and guest memory.");
        psprecomp::Runtime runtime;
        write_boot_report("runtime-create-complete", "PSP runtime allocated.");
        // Keep verbose per-display-list GE console output opt-in. On hardware,
        // printing every enqueue/callback floods the lower screen and stalls
        // the ARM11 frame loop. Bounded runtime events remain available below.
        runtime.frontier_diagnostics = BEN10_FRONTIER_DIAGNOSTICS != 0;
        runtime.event_budget = 768u;
        runtime.event_type_limits["hle_hit"] = 256u;
        runtime.event_type_limits["missing_hle"] = 128u;
        runtime.event_type_limits["allegrex_break"] = 64u;
        runtime.event_type_limits["unsupported_instruction"] = 64u;
        runtime.event_type_limits["stop"] = 8u;
        runtime.event_type_limits["guest_transfer"] = 0u;
        write_boot_report("kernel-create-start", "Initializing emulated kernel services.");
        p3p3ds::KernelState kernel;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v319-sas-fast.flag","rb")){std::fclose(f);psp::v319::enabled=true;}
        write_boot_report("v319-sas-fast",psp::v319::enabled?"active=1":"active=0");
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v344-sas-view.flag","rb")){
            const auto c=std::fgetc(f);std::fclose(f);
            psp::v344::mode=c=='A'?psp::v344::Mode::Audit:c=='P'?psp::v344::Mode::Fast:psp::v344::Mode::Off;
        }
#ifdef PSP_V356_HOT_DISPATCH
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v356-hot-dispatch.flag","rb")){
            const auto c=std::fgetc(f);std::fclose(f);
            if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
                psp::v356::mode=c=='A'?psp::v356::Mode::Audit:c=='P'?psp::v356::Mode::Fast:psp::v356::Mode::Off;
        }
#endif
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v349-group-copy.flag","rb")){
            const auto c=std::fgetc(f);std::fclose(f);
            psp::v349::mode=c=='A'?psp::v349::Mode::Audit:c=='P'?psp::v349::Mode::Fast:psp::v349::Mode::Off;
        }
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v347-sas-vag.flag","rb")){std::fclose(f);psp::v347::enabled=true;}
#ifdef PSP_V318_SOURCE
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v318-local-count.flag","rb")){std::fclose(f);psp::v318::enabled=true;}
        write_boot_report("v318-local-count",psp::v318::enabled?"active=1":"active=0");
#endif
#ifdef PSP_V313_NO_CENSUS
        // Feature census only updates observational maps per draw. The GE
        // register, vertex, texture, render, synchronization and guest logic
        // remain the original paths. Diagnostic opt-in allows same-binary A/B.
        kernel.ge().census=false;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v313-enable-census.flag","rb")){
            std::fclose(f);kernel.ge().census=true;
        }
        write_boot_report("v313-ge-feature-census",kernel.ge().census?"active=1":"active=0");
#endif
        write_boot_report("kernel-create-complete", "Emulated kernel services initialized.");
        NdspAudioOutput audio_output;
#ifdef PSP_V442_AUDIO_FLUSH
        audio_output.configure_flush442();
#endif
        std::printf("[BOOT] Starting NDSP audio...\n");
        write_boot_report("ndsp-init-start", "Initializing native DSP audio output.");
        const bool audio_ready = audio_output.initialize();
        write_boot_report("ndsp-init-complete", audio_ready ? "DSP ready" : "DSP unavailable; continuing silently");
        if(FILE* f357=std::fopen(PSP_REPORT_ROOT "/v357-sas-suffix.flag","rb")){
            const auto c=std::fgetc(f357);std::fclose(f357);
            bool conflict=false;
            for(const char* name:{PSP_REPORT_ROOT "/v342-audio-copy.flag",PSP_REPORT_ROOT "/v339-seal-core1.flag"})
                if(FILE* f=std::fopen(name,"rb")){std::fclose(f);conflict=true;}
            bool new357=false;
            const bool active=!conflict&&audio_ready&&audio_output.worker_active()&&
                (c=='A'||c=='P')&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"&&
                R_SUCCEEDED(APT_CheckNew3DS(&new357))&&new357&&audio_output.enable_copy342();
            if(active){
                psp::v357::hook={&audio_output,
                    [](void* o,psp::v357::Work fn,void* arg){return static_cast<NdspAudioOutput*>(o)->submit_copy342(fn,arg);},
                    [](void* o){static_cast<NdspAudioOutput*>(o)->wait_copy342();}};
                psp::v357::mode=c=='A'?psp::v357::Mode::Audit:psp::v357::Mode::Fast;
            }
            write_boot_report("v357-sas-suffix",active?"active=1 existing_audio_thread=1 audio_first=1":"active=0 original serial retained");
        }

#if defined(PSP_GE_V39) && defined(PSP_GENERIC_ISO_LAUNCHER)
        bool prefetch_enabled=direct_gpu && BEN10_GE_WORKER_MODE==0;
#ifdef PSP_V64_PARALLEL_PACK
        psp::v64::Lifetime v64_lifetime;
        psp::v67::Lifetime v67_lifetime;
        bool new64=false;
        bool pack64=direct_gpu && R_SUCCEEDED(APT_CheckNew3DS(&new64)) && new64;
        if(auto* f=std::fopen(PSP_REPORT_ROOT "/v64-serial.flag","rb")){std::fclose(f);pack64=false;}
#ifdef PSP_V67_ASYNC_DEFAULT
        bool queue67=true;
#else
        bool queue67=false;
#endif
        if(auto* f=std::fopen(PSP_REPORT_ROOT "/v67-queue.flag","rb")) {std::fclose(f);queue67=true;}
        if(auto* f=std::fopen(PSP_REPORT_ROOT "/v67-sync.flag","rb")) {std::fclose(f);queue67=false;}
        if(pack64 && (queue67?psp::v67::queue.start():psp::v64::worker.start())) {
            bool hybrid=false;
            if(auto* f=std::fopen(PSP_REPORT_ROOT "/v65-hybrid-prefetch.flag","rb")) {std::fclose(f);hybrid=true;}
            if(!hybrid)prefetch_enabled=false;
            write_boot_report("v64-core2",queue67?
                "Bounded immutable snapshot queue requested on core 2; owner publishes before GPU draw.":hybrid?
                "Priority core-2 vertex packing plus lower-priority event-driven immutable read-ahead.":
                "Private vertex packing worker requested on core 2; GPU remains on core 0.");
        } else write_boot_report("v64-core2","Serial geometry fallback; original prefetch policy retained.");
#endif
        if(FILE* flag=std::fopen(PSP_REPORT_ROOT "/v39-prefetch-reference.flag","rb")){std::fclose(flag);prefetch_enabled=false;}
        const bool prefetch_started=prefetch_enabled && loose39 && loose39->enable_prefetch();
        write_boot_report("v39-prefetch",prefetch_started?"Core 2 immutable read-ahead worker started.":"Direct SD read fallback; no competing GPU worker.");
#endif
        std::printf("[BOOT] NDSP returned. Loading guest image...\n");
        if (audio_ready) {
            kernel.audio().set_sink([&audio_output](unsigned channel, std::uint64_t start_us,
                const std::vector<std::int16_t> &pcm) {
                audio_output.enqueue(channel, start_us, pcm);
            });
        } else {
            std::printf("WARNING: NDSP audio initialization failed; continuing without PCM output.\n");
        }
        write_boot_report("relocate-start", "Loading ELF segments and applying relocations.");
        const auto relocation = elf.load_and_relocate(runtime.memory(), kLoadBase);
        write_boot_report("relocate-complete", "ELF load and relocation returned.");
        if (
#ifndef PSP_GENERIC_ISO_LAUNCHER
            relocation.total == 0u ||
#endif
            relocation.unsupported != 0u || relocation.invalid != 0u)
            throw std::runtime_error("BOOT.BIN relocation validation failed; refusing to start guest code.");
#ifdef PSP_GENERIC_ISO_LAUNCHER
        bool shared_stack474=false;
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v474-shared-stack.flag","rb")){
                const auto mode=std::fgetc(f);std::fclose(f);shared_stack474=mode=='P';
            }
        }
        const auto layout=ben10::configure_guest_memory(kernel,elf,kLoadBase,shared_stack474);
        write_boot_report("v474-stack-policy",shared_stack474?"shared bounded user RAM":"fixed arena");
#ifdef PSP_V474_WAD_PROBE
        psp::v474::wad.failure_sink=[](const psp::v474::Probe& s) noexcept {
            char row[192];std::snprintf(row,sizeof(row),"object=%08lX size=%lu request=%lu free=%lu caller=%08lX",
                (unsigned long)s.object,(unsigned long)s.size,(unsigned long)s.last_request,
                (unsigned long)s.last_free,(unsigned long)s.caller);
            write_boot_report("v474-wad-oom",row);
        };
#endif
        char memory_detail[128]{};
        std::snprintf(memory_detail,sizeof(memory_detail),"heap=%08lX..%08lX stack=%08lX..%08lX free=%lu",
            static_cast<unsigned long>(layout.heap_begin),static_cast<unsigned long>(layout.heap_end),
            static_cast<unsigned long>(layout.stack_begin),static_cast<unsigned long>(layout.stack_end),
            static_cast<unsigned long>(kernel.sysmem().total_free_memory()));
        write_boot_report("guest-memory-layout",memory_detail);
#endif
        const auto module = elf.find_module_info(runtime.memory(), kLoadBase);
        if (!module) {
            throw std::runtime_error(
                "Could not locate a valid 52-byte SceModuleInfo in any loaded PT_LOAD or named section. "
                "Relocations completed, but PRX module metadata discovery failed.");
        }
        // SceModuleInfo.gp is normally an absolute PSP guest address after
        // PRX relocation. Some dumps/builds retain a module-relative value;
        // normalize that only when it is clearly below the PSP load window.
        std::uint32_t module_gp = module->gp;
        if (module_gp != 0u && module_gp < kLoadBase) {
            const std::uint64_t rebased = static_cast<std::uint64_t>(module_gp) + kLoadBase;
            if (rebased <= 0xFFFFFFFFull) module_gp = static_cast<std::uint32_t>(rebased);
        }

        constexpr std::array<std::uint8_t, 16> kGpMemoryOpcodes{{
            0x20u, 0x21u, 0x22u, 0x23u, 0x24u, 0x25u, 0x26u, 0x27u,
            0x28u, 0x29u, 0x2Au, 0x2Bu, 0x2Cu, 0x2Du, 0x2Eu, 0x2Fu
        }};
        std::uint32_t gp_relative_accesses = 0u;
        std::uint32_t first_gp_relative_pc = 0u;
        if (module_gp == 0u) {
            for (const auto &section : elf.sections()) {
                if ((section.flags & 0x4u) == 0u || section.size < 4u) continue;
                for (std::uint32_t offset = 0u; offset + 4u <= section.size; offset += 4u) {
                    std::uint32_t instruction = 0u;
                    try { instruction = elf.read_word_at_vaddr(section.address + offset); }
                    catch (const std::exception &) { break; }
                    const std::uint8_t opcode = static_cast<std::uint8_t>(instruction >> 26u);
                    const std::uint8_t base = static_cast<std::uint8_t>((instruction >> 21u) & 31u);
                    if (base != 28u || std::find(kGpMemoryOpcodes.begin(), kGpMemoryOpcodes.end(), opcode) == kGpMemoryOpcodes.end())
                        continue;
                    if (gp_relative_accesses++ == 0u)
                        first_gp_relative_pc = elf.is_psp_prx() ? kLoadBase + section.address + offset : section.address + offset;
                }
            }

            if (gp_relative_accesses != 0u) {
                // MIPS O32 convention: _gp is commonly 0x7ff0 bytes above
                // the start of the small-data/GOT window. Prefer a writable,
                // allocated data section as the base. This is a guarded
                // fallback, not an unconditional guess: the resulting GP
                // must be aligned and mapped in the relocated PSP image.
                std::uint32_t fallback_gp_base = 0u;
                for (const auto &section : elf.sections()) {
                    if ((section.flags & 0x3u) != 0x3u || section.size == 0u) continue;
                    const std::uint64_t guest_base = static_cast<std::uint64_t>(section.address) +
                        (elf.is_psp_prx() ? kLoadBase : 0u);
                    if (guest_base > 0xFFFFFFFFull) continue;
                    const auto candidate_base = static_cast<std::uint32_t>(guest_base);
                    if (fallback_gp_base == 0u || candidate_base < fallback_gp_base)
                        fallback_gp_base = candidate_base;
                }
                if (fallback_gp_base != 0u) {
                    const std::uint64_t candidate_gp =
                        static_cast<std::uint64_t>(fallback_gp_base) + 0x7FF0u;
                    if (candidate_gp <= 0xFFFFFFFFull)
                        module_gp = static_cast<std::uint32_t>(candidate_gp);
                }
                if (module_gp == 0u || (module_gp & 3u) != 0u ||
                    !runtime.memory().contains(module_gp, 4u)) {
                    char message[256]{};
                    std::snprintf(message, sizeof(message),
                        "SceModuleInfo '%s' has GP=0 and %lu GP-relative memory accesses (first PC 0x%08lX); "
                        "no validated _gp or writable-data+0x7FF0 fallback exists.",
                        module->name.c_str(), static_cast<unsigned long>(gp_relative_accesses),
                        static_cast<unsigned long>(first_gp_relative_pc));
                    throw std::runtime_error(message);
                }
                char detail[192]{};
                std::snprintf(detail, sizeof(detail),
                    "SceModuleInfo GP was zero; resolved fallback GP=0x%08lX from writable allocated data base + 0x7FF0 after detecting %lu GP-relative accesses.",
                    static_cast<unsigned long>(module_gp),
                    static_cast<unsigned long>(gp_relative_accesses));
                write_boot_report("gp-validation", detail);
            } else {
                write_boot_report("gp-validation",
                    "SceModuleInfo GP is zero; executable-section scan found no GP-relative load/store instructions. "
                    "Accepted zero GP as valid for this -G0-compatible image.");
            }
        }

        if (module_gp != 0u && ((module_gp & 3u) != 0u || !runtime.memory().contains(module_gp, 4u))) {
            char message[224]{};
            std::snprintf(message, sizeof(message),
                "SceModuleInfo '%s' at 0x%08lX has raw GP=0x%08lX, resolved GP=0x%08lX, "
                "which is unaligned or outside mapped PSP GuestMemory.",
                module->name.c_str(), static_cast<unsigned long>(module->address),
                static_cast<unsigned long>(module->gp), static_cast<unsigned long>(module_gp));
            throw std::runtime_error(message);
        }
        if (!runtime.memory().contains(kStackBase, kStackSize))
            throw std::runtime_error("PSP guest memory does not contain the configured root stack.");
        runtime.memory().zero(kStackBase, kStackSize);
        runtime.cpu().gpr[26] = kStackPointer;
        runtime.cpu().gpr[28] = module_gp;
        runtime.cpu().gpr[29] = kStackPointer;
        runtime.cpu().gpr[30] = kStackPointer;
        runtime.cpu().gpr[31] = kThreadReturn;

#if !defined(PSP_GENERIC_ISO_LAUNCHER) || defined(PSP_GENERIC_AOT)
        write_boot_report("aot-register-start", "Applying generated patches and registering AOT functions.");
        psprecomp::apply_generated_patches(runtime.memory());
        psprecomp::register_generated_functions(runtime);
        write_boot_report("aot-register-complete", "Generated function registration returned.");
        if (runtime.function_count() == 0u)
            throw std::runtime_error("No AOT functions were linked into the 3DS executable.");
#endif

        kernel.umd().set_medium_present(true);
#ifdef PSP_GENERIC_ISO_LAUNCHER
        kernel.io().mount("disc0:",disc);
#else
        kernel.io().mount("disc0:",iso);
#endif
        write_boot_report("disc0-mounted", "PSP UMD filesystem mounted as disc0:.");
        std::filesystem::create_directories(std::string(kRoot) + "/ms0/PSP/SAVEDATA");
        kernel.io().mount("ms0:", std::make_shared<p3p3ds::vfs::HostFileSystem>(std::string(kRoot) + "/ms0"), true);
        write_boot_report("ms0-mounted", "Writable PSP memory stick mounted below " PSP_REPORT_ROOT "/ms0.");
        kernel.savedata().root = std::string(kRoot) + "/ms0/PSP/SAVEDATA";
        kernel.threads().init_root_thread("root", entry, kStackPointer, module_gp);

        std::set<std::uint32_t> stubs;
        std::vector<std::tuple<std::string, std::uint32_t, std::uint32_t>> imports;
        for (const auto &import : elf.scan_imports(runtime.memory(), *module)) {
            stubs.insert(import.stub_address);
            imports.emplace_back(import.library, import.nid, import.stub_address);
#ifdef PSP_GENERIC_ISO_LAUNCHER
            g_static_imports[import.stub_address] = {import.library, import.nid};
            runtime.register_function(import.stub_address, &interpreted_import, import.library + "::interpreted");
#endif
        }
        write_boot_import_report(iso_path, runtime_boot_sha256, entry, module_gp,
#if defined(PSP_GENERIC_ISO_LAUNCHER) && !defined(PSP_GENERIC_AOT)
            relocation, 0u, imports);
#else
            relocation, runtime.function_count(), imports);
#endif
#ifdef PSP_GENERIC_ISO_LAUNCHER
        // The relocated guest memory owns executable segments now.
        // Do not retain the entire original ELF file while the guest runs.
        elf = psprecomp::Elf32Image{};
#endif
        kernel.modules().set_host_imports(std::move(imports));
        kernel.threads().set_import_stubs(std::move(stubs));
        write_boot_report("imports-registered", "Static PSP import stubs registered with the runtime and ThreadMan.");
#ifdef PSP_V171_VM_CENSUS
        if(FILE* f171=std::fopen(PSP_REPORT_ROOT "/v171-vm-census.flag","rb")){
            std::fclose(f171);psp::v171::profile.enabled=true;
            write_boot_report("v171-vm-census","Diagnostic original VM instruction dispatch, combat only.");
        }
#endif
#ifdef PSP_V152_NO_STARVATION
        static_assert(psprecomp::g_runtime_starvation_interval_fast==0u);
        write_boot_report("v152-no-starvation-hook","Native direct-call cadence compile-time zero; optional hook setter absent at link.");
#endif
#ifdef PSP_GE_V149
#ifdef PSP_V265_PLAIN_CACHE
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v265-plain-cache-audit.flag","rb")){
            std::fclose(f);psp::v265::cache.enabled=true;psp::v265::cache.audit=true;
            write_boot_report("v265-plain-cache","Audit exact pure original register run cache");
        }else if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v265-plain-cache-proof.flag","rb")){
            std::fclose(f);psp::v265::cache.enabled=true;
            write_boot_report("v265-plain-cache","Exact pure original register run cache");
        }
#endif
#ifdef PSP_V359_REGISTERS
        if(FILE* f359=std::fopen(PSP_REPORT_ROOT "/v359-ge-registers.flag","rb")){
            const int c=std::fgetc(f359);std::fclose(f359);
            if(c=='A'||c=='P')psp::v359::mode=c=='A'?psp::v359::Mode::Audit:psp::v359::Mode::Fast;
            write_boot_report("v359-ge-registers","Exact side-effect-free register runs; address commands unchanged");
        }
#endif
#ifdef PSP_V360_GE_PROFILE
        if(FILE* f360=std::fopen(PSP_REPORT_ROOT "/v360-ge-owner-profile.flag","rb")){
            std::fclose(f360);psp::v360::armed=true;
            write_boot_report("v360-ge-owner-profile","Jittered sampled inclusive owner GE iterations; diagnostic not FPS score");
        }
#endif
#ifdef PSP_V361_CALLBACK_STACK
        if(FILE* f361=std::fopen(PSP_REPORT_ROOT "/v361-ge-callback-stack.flag","rb")){
            const int c=std::fgetc(f361);std::fclose(f361);
            if(c=='A'||c=='P')psp::v361::mode=c=='A'?psp::v361::Mode::Audit:psp::v361::Mode::Fast;
        }
#endif
#ifdef PSP_V362_SNAPSHOT_EPOCH
        if(FILE* f363=std::fopen(PSP_REPORT_ROOT "/v363-snapshot-slots.flag","rb")){
            const int c=std::fgetc(f363);std::fclose(f363);
            if(c=='A'||c=='P')psp::v363::mode=c=='A'?psp::v363::Mode::Audit:psp::v363::Mode::Fast;
        }
        if(FILE* f362=std::fopen(PSP_REPORT_ROOT "/v362-snapshot-epoch.flag","rb")){
            const int c=std::fgetc(f362);std::fclose(f362);
            if(c=='A'||c=='P')psp::v362::mode=c=='A'?psp::v362::Mode::Audit:psp::v362::Mode::Fast;
        }
#endif
        if(FILE* f371=std::fopen(PSP_REPORT_ROOT "/v371-unroll-copy.flag","rb")){
            const int c=std::fgetc(f371);std::fclose(f371);
            if(c=='A'||c=='P')psp::v371::mode=c=='A'?psp::v371::Mode::Audit:psp::v371::Mode::Fast;
        }
        if(FILE* f367=std::fopen(PSP_REPORT_ROOT "/v367-snapshot-vfp.flag","rb")){
            const int c=std::fgetc(f367);std::fclose(f367);
            if(c=='A'||c=='P')psp::v367::mode=c=='A'?psp::v367::Mode::Audit:psp::v367::Mode::Fast;
        }
        if(FILE* f365=std::fopen(PSP_REPORT_ROOT "/v365-snapshot-burst.flag","rb")){
            const int c=std::fgetc(f365);std::fclose(f365);
            if(c=='A'||c=='P')psp::v365::mode=c=='A'?psp::v365::Mode::Audit:psp::v365::Mode::Fast;
        }
#ifdef PSP_V374_PRUNE_DORMANT
        write_boot_report("v374-production-prune","Disabled diagnostic-only mixed-run and redundant-write branches; stable V365 only.");
#else
        if(FILE* f149=std::fopen(PSP_REPORT_ROOT "/v149-ge-mixed-run.flag","rb")){
            std::fclose(f149);psp::v149::enabled=true;
            write_boot_report("v149-ge-mixed-run","Validated mixed plain/address runs, no draw or control crossing.");
        }
#endif
#endif
#ifdef PSP_V137_SCHEDULER_PROOF
        if(FILE* f137=std::fopen(PSP_REPORT_ROOT "/v137-scheduler-proof.flag","rb")){
            std::fclose(f137);psp::v137::enabled=runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            if(FILE* audit137=std::fopen(PSP_REPORT_ROOT "/v137-scheduler-audit.flag","rb")){
                std::fclose(audit137);psp::v137::audit_stride=1;
            }
            write_boot_report("v137-scheduler-proof",("enabled="+std::to_string(psp::v137::enabled)+" audit_stride="+std::to_string(psp::v137::audit_stride)).c_str());
        }
#endif
#ifdef PSP_V158_DIRECT_LEAF
        if(FILE* leaf373=std::fopen(PSP_REPORT_ROOT "/v373-transaction-leaf.flag","rb")){
            const auto c=std::fgetc(leaf373);std::fclose(leaf373);
            if((c=='A'||c=='P')&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"&&
               (psp::v130::authenticate(static_cast<const psprecomp::GuestMemory&>(runtime.memory()),[&](auto pc){return runtime.has_function(pc);})&2u))
                psp::v373::mode=c=='A'?psp::v373::Mode::Audit:psp::v373::Mode::Fast;
        }
        if(FILE* leaf158=std::fopen(PSP_REPORT_ROOT "/v158-direct-leaf.flag","rb")){
            std::fclose(leaf158);
            if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
                psp::v130::enabled=psp::v130::authenticate(static_cast<const psprecomp::GuestMemory&>(runtime.memory()),[&](auto pc){return runtime.has_function(pc);})&2u;
            write_boot_report("v158-direct-leaf",("verified_mask="+std::to_string(psp::v130::enabled)).c_str());
        }
#endif
#ifdef PSP_V130_NATIVE_LEAF
        if(FILE* leaf130=std::fopen(PSP_REPORT_ROOT "/v130-native-leaf.flag","rb")){
            std::fclose(leaf130);
            if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
                psp::v130::enabled=psp::v130::authenticate(static_cast<const psprecomp::GuestMemory&>(runtime.memory()),[&](auto pc){return runtime.has_function(pc);});
            write_boot_report("v130-native-leaf",("verified_mask="+std::to_string(psp::v130::enabled)).c_str());
        }
#endif

        ben10::v21::GuestLogBudget guest_log;
        kernel.io().console_sink=[&guest_log](std::uint32_t fd,std::string_view message) {
            if(guest_log.allow()){
                const auto n=static_cast<int>(std::min<std::size_t>(message.size(),180u));
                std::printf("[PSP IO %lu #%llu] %.*s\n",static_cast<unsigned long>(fd),
                    static_cast<unsigned long long>(guest_log.calls),n,message.data());
            }
        };
        auto input = std::make_shared<ConsoleInput>();
        kernel.input().source = input;
#ifdef PSP_GENERIC_ISO_LAUNCHER
        input->load_replay(PSP_REPORT_ROOT "/input-replay.txt");
        if(FILE*f=std::fopen(PSP_REPORT_ROOT "/v670-avc-native-row.flag","rb")){const int m=std::fgetc(f);ben10::media_v670::mode=m=='A'?1u:m=='P'?2u:0u;std::fclose(f);}

#endif
        psp_compat::SavedataPicker savedata_picker;
#ifdef PSP_GE_V29
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v29-reference.flag","rb")){
            std::fclose(flag);ben10::v29::enabled=false;
        }
#endif
#ifdef PSP_V25_SYNC
        ge_context.v25_sync.enabled=true;
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v25-legacy-ge.flag","rb")) {
            std::fclose(flag);ge_context.v25_sync.enabled=false;
        }
        write_boot_report("ge-v25-profile",ge_context.v25_sync.enabled?"Selective color-target checks and bounded native cooldown.":"V24 graphics control.");
#endif
#ifdef PSP_GE_V27
#ifdef PSP_GE_V28
        ben10::v27::fast_fragments=false;
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v28-fast-fragments.flag","rb")){
            std::fclose(flag);ben10::v27::fast_fragments=true;
        }
#endif
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v27-reference.flag","rb")){
            std::fclose(flag);ben10::v27::fast_fragments=false;
        }
#ifdef PSP_V25_SYNC
        ge_context.v25_sync.adaptive=ben10::v27::fast_fragments;
#ifdef PSP_GE_V28
#ifdef PSP_GE_V29
        ge_context.v25_sync.adaptive=true;
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v29-reference.flag","rb")){
            std::fclose(flag);ge_context.v25_sync.adaptive=false;
        }
#else
        ge_context.v25_sync.adaptive=false;
#endif
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v28-adaptive.flag","rb")){
            std::fclose(flag);ge_context.v25_sync.adaptive=true;
        }
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v28-reference.flag","rb")){
            std::fclose(flag);ge_context.v28_preflight=false;
            ge_context.v25_sync.adaptive=false;ben10::v27::fast_fragments=false;
        }
        write_boot_report("ge-v28-profile",ge_context.v28_preflight?"Early mixed-target rejection; V26 compatibility defaults.":"V28 reference: early preflight disabled.");
#endif
#endif
        write_boot_report("ge-v27-profile",ben10::v27::fast_fragments?"Adaptive native retry, early alpha, conditional depth.":"V25 raster and fixed retry control.");
#endif
#ifdef PSP_V26_TEXTURE_CACHE
#ifdef PSP_GE_V27
        // V26 did not improve the measured gameplay window. Keep it opt-in.
#ifdef PSP_GE_V28
        ben10::v26::textures.enabled=true;
#ifdef PSP_GE_V29
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v29-reference.flag","rb")){
            std::fclose(flag);ben10::v26::textures.dense_enabled=false;
        }
        write_boot_report("ge-v29-profile",ben10::v26::textures.dense_enabled?"Exact dense texel reuse; bounded memory.":"V28 sparse texture control.");
#endif
#else
        ben10::v26::textures.enabled=false;
#endif
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v26-textures.flag","rb")){
            std::fclose(flag);ben10::v26::textures.enabled=true;
        }
#endif
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v26-legacy-textures.flag","rb")){
            std::fclose(flag);ben10::v26::textures.enabled=false;
        }
        write_boot_report("ge-v26-profile",ben10::v26::textures.enabled?"Exact cross-draw decoded texture cache.":"V25 texture reference.");
#endif
        write_boot_report("hle-registration-starting", "Registering PSP HLE modules and GE-to-PICA200 renderer.", &ge_context);
#ifdef PSP_GE_V30
        p3p3ds::n3ds::GpuRenderer *gpu30=nullptr;
#ifdef PSP_V117_SNAPSHOT_REPLAY
        psp::v117::SnapshotReplayRenderer *snapshot117=nullptr;
        bool snapshot_full_requested=false,snapshot_full_active=false;
#endif
#ifdef PSP_GE_V33
        std::uint64_t v33_preload_ticks=0;
#endif
        if(direct_gpu) {
            // No async GE thread: Citro3D runs on this thread only. The audio
            // worker remains separate. The backend retains both PSP color targets.
            ben10::register_psp_hle_modules(runtime,kernel,nullptr,nullptr,nullptr,nullptr,{});
#if defined(PSP_GE_V38) && defined(PSP_GE_V55)
            if(FILE* flag=std::fopen(PSP_REPORT_ROOT "/v483-geometry-retain.flag","rb")){
                psp::v483::enabled=std::fgetc(flag)=='P';std::fclose(flag);
            }
#endif
#ifdef PSP_GE_V44
            if(FILE* flag=std::fopen(PSP_REPORT_ROOT "/v484-vertex-direct.flag","rb")){
                const auto c=std::fgetc(flag);std::fclose(flag);
                if(c=='A'||c=='P')psp::v44::v484_mode=c=='A'?psp::v44::V484Mode::Audit:psp::v44::V484Mode::Direct;
            }
#endif
#if defined(PSP_GE_V38) && defined(PSP_GE_V55)
            if(FILE* flag=std::fopen(PSP_REPORT_ROOT "/v489-geometry-admit.flag","rb")){
                const auto c=std::fgetc(flag);std::fclose(flag);if(c=='P'||c=='D')psp::v489::mode=c=='P'?psp::v489::Mode::Force:psp::v489::Mode::Adaptive;
            }
#endif
            auto native=std::make_unique<p3p3ds::n3ds::GpuRenderer>();
            gpu30=native.get();
#ifdef PSP_V789_HUD_ROUTER
            if(hud789_requested&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
                const bool ready789=gpu30->enable_hud789(PSP_REPORT_ROOT "/hud-layout-v789.txt");
                write_boot_report("v789-hud-status",ready789?"enabled=1 original HUD rules loaded":"enabled=0 original rendering retained");
            }
#endif

#ifdef PSP_GE_V32
            bool native_enabled=true;
            if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v32-reference.flag","rb")){
                std::fclose(flag);native_enabled=false;
            }
#ifdef PSP_GE_V33
            // Leave margin for later guest/kernel allocations. mallinfo's free
            // arena alone excludes capacity not yet requested by newlib.
            const auto heap_used=static_cast<std::uint64_t>(std::max<std::int64_t>(0,mallinfo().uordblks));
            constexpr std::uint64_t reserve=12ull<<20;
            const auto available=std::uint64_t(__ctru_heap_size)>heap_used+reserve?
                std::uint64_t(__ctru_heap_size)-heap_used-reserve:0ull;
            gpu30->set_native_resident_budget(static_cast<std::size_t>(std::min<std::uint64_t>(12ull<<20,available)));
            const auto preload_start=svcGetSystemTick();
#endif
            if(native_enabled && gpu30->load_native_textures(PSP_REPORT_ROOT "/native-textures.bin")) {
                const auto detail=std::string("entries=")+std::to_string(gpu30->native_texture_entries());
                write_boot_report("v32-native-textures",detail.c_str());
            } else {
                write_boot_report("v32-native-textures",native_enabled?"No valid native bank; original decoder retained.":"Disabled for A/B comparison.");
            }
#ifdef PSP_GE_V33
            v33_preload_ticks=svcGetSystemTick()-preload_start;
            const auto &n=gpu30->native_texture_stats();
            const auto v33_config=std::string("linear_capacity=")+std::to_string(__ctru_linear_heap_size)+
                " heap_capacity="+std::to_string(__ctru_heap_size)+
                " texture_budget="+std::to_string(gpu30->texture_budget())+
                " resident_capacity="+std::to_string(gpu30->native_resident_capacity())+
                " resident_entries="+std::to_string(n.resident_entries)+
                " preload_bytes="+std::to_string(n.preload_bytes)+
                " preload_ticks="+std::to_string(v33_preload_ticks);
            write_boot_report("v33-memory-profile",v33_config.c_str());
#ifdef PSP_GE_V36
            // Size the independent snapshot cache AFTER preloading the bank.
            // Leave at least 8 MiB headroom for later guest/kernel allocations.
            const auto snapshot_used=static_cast<std::uint64_t>(std::max<std::int64_t>(0,mallinfo().uordblks));
            constexpr std::uint64_t snapshot_reserve=8ull<<20;
            auto snapshot_budget=std::uint64_t(__ctru_heap_size)>snapshot_used+snapshot_reserve
                ? std::min<std::uint64_t>(4ull<<20,std::uint64_t(__ctru_heap_size)-snapshot_used-snapshot_reserve):0ull;
            if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v36-hash-reference.flag","rb")) {
                std::fclose(flag); snapshot_budget=0;
            }
            gpu30->set_texture_identity_budget(static_cast<std::size_t>(snapshot_budget));
#ifdef PSP_GE_V39
            // Share V36's existing ordinary-heap budget with the geometry
            // bank rather than stacking both caches. Preserve the 8 MiB reserve.
            const auto budget39=std::min<std::uint64_t>(2ull<<20,snapshot_budget);
            bool geometry_enabled=true;
            if(FILE* flag=std::fopen(PSP_REPORT_ROOT "/v39-geometry-reference.flag","rb")){std::fclose(flag);geometry_enabled=false;}
            if(geometry_enabled && gpu30->load_native_geometry(PSP_REPORT_ROOT "/native-geometry.bin",runtime_boot_sha256,static_cast<std::size_t>(budget39))){
                gpu30->set_texture_identity_budget(static_cast<std::size_t>(snapshot_budget-gpu30->native_geometry_stats().resident_bytes));
                write_boot_report("v39-native-geometry","Exact local prepared model bank loaded; shares V36 cache budget.");
            } else write_boot_report("v39-native-geometry","No valid bank or insufficient headroom; original vertex decoder retained.");
            if(FILE* flag=std::fopen(PSP_REPORT_ROOT "/v39-capture.flag","rb")){
                std::fclose(flag);
                if(geometry_enabled && gpu30->capture_native_geometry(PSP_REPORT_ROOT "/native-geometry.raw",runtime_boot_sha256))
                    write_boot_report("v39-geometry-capture","Private local geometry capture enabled.");
            }
#endif
#endif
#endif
            // Capture is explicit and local only; don't time capture as gameplay.
            if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v32-capture.flag","rb")){
                std::fclose(flag);
                if(gpu30->capture_native_textures(PSP_REPORT_ROOT "/native-textures.raw"))
                    write_boot_report("v32-capture","Local texture capture enabled; quit cleanly before copying.");
                else write_boot_report("v32-capture","Capture unavailable or previous raw file exists; preserve it.");
            }
#endif
#ifdef PSP_V117_SNAPSHOT_REPLAY
            if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v117-snapshot-replay.flag","rb")){
                std::fclose(flag);
                auto buffered117=std::make_unique<psp::v117::SnapshotReplayRenderer>(std::move(native));
                snapshot117=buffered117.get();
                if(FILE* full133=std::fopen(PSP_REPORT_ROOT "/v133-all-gameplay.flag","rb")){
                    std::fclose(full133);snapshot_full_requested=true;
                }
#ifdef PSP_V119_SNAPSHOT_WORKER
                if(FILE *async_flag=std::fopen(PSP_REPORT_ROOT "/v119-snapshot-worker.flag","rb")){
                    std::fclose(async_flag);
                    struct SnapshotEvents119{LightEvent wake,done;};
                    static SnapshotEvents119 events119;
                    LightEvent_Init(&events119.wake,RESET_ONESHOT);
                    LightEvent_Init(&events119.done,RESET_ONESHOT);
                    psp::v118::Hooks hooks119;
                    hooks119.start=ge_context.ge_worker_hooks.start;
                    hooks119.join=ge_context.ge_worker_hooks.join;
                    hooks119.events=&events119;
                    hooks119.wait_job=[](void* p)noexcept{LightEvent_Wait(&static_cast<SnapshotEvents119*>(p)->wake);};
                    hooks119.signal_job=[](void* p)noexcept{LightEvent_Signal(&static_cast<SnapshotEvents119*>(p)->wake);};
                    hooks119.wait_done=[](void* p)noexcept{LightEvent_Wait(&static_cast<SnapshotEvents119*>(p)->done);};
                    hooks119.signal_done=[](void* p)noexcept{LightEvent_Signal(&static_cast<SnapshotEvents119*>(p)->done);};
                    // Only the acquisition whose original finish leaf was observed in
                    // all 3707 live callbacks may enable this experimental path.
                    const bool authenticated124=runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
                    const bool active119=authenticated124&&buffered117->start_worker(std::move(hooks119));
                    if(active119)if(FILE* f339=std::fopen(PSP_REPORT_ROOT "/v339-seal-core1.flag","rb")){
                        std::fclose(f339);
                        bool is_new339=false,active339=false;
                        if(audio_output.worker_active()&&R_SUCCEEDED(APT_CheckNew3DS(&is_new339))&&is_new339){
                            static SnapshotEvents119 events339;
                            LightEvent_Init(&events339.wake,RESET_ONESHOT);LightEvent_Init(&events339.done,RESET_ONESHOT);
                            psp::v118::Hooks h339;
                            h339.start=[](void(*entry)(void*),void* arg){
                                g_copy_raw339.store(-1);g_copy_ideal339.store(-1);
                                g_copy_launch339.entry=entry;g_copy_launch339.arg=arg;
                                g_copy_launch339.state.store(ben10::GeWorkerLaunch::kPending);
                                g_copy_launch339.on_started=[]{
                                    g_copy_raw339.store(svcGetProcessorID());s32 ideal=-1;
                                    if(R_SUCCEEDED(svcGetThreadIdealProcessor(&ideal,CUR_THREAD_HANDLE)))
                                        g_copy_ideal339.store(checked_core(ideal));
                                };
                                CopyPlatform339 platform;void* handle=nullptr;
                                const auto state=ben10::start_ge_worker(platform,&g_copy_launch339,handle,500u);
                                if(state!=ben10::GeWorkerStart::Running)return false;
                                g_copy_thread339=static_cast<Thread>(handle);return true;
                            };
                            h339.join=[](){if(g_copy_thread339){threadJoin(g_copy_thread339,U64_MAX);threadFree(g_copy_thread339);g_copy_thread339=nullptr;}};
                            h339.events=&events339;
                            h339.wait_job=[](void* p)noexcept{LightEvent_Wait(&static_cast<SnapshotEvents119*>(p)->wake);};
                            h339.signal_job=[](void* p)noexcept{LightEvent_Signal(&static_cast<SnapshotEvents119*>(p)->wake);};
                            h339.wait_done=[](void* p)noexcept{LightEvent_Wait(&static_cast<SnapshotEvents119*>(p)->done);};
                            h339.signal_done=[](void* p)noexcept{LightEvent_Signal(&static_cast<SnapshotEvents119*>(p)->done);};
                            active339=buffered117->start_copy_worker339(std::move(h339));
                        }
                        write_boot_report("v339-seal-core1",active339?"active=1 requested_core=1 priority=0x38 audio_priority=0x30":"active=0 original serial seal retained");
                    }
#ifdef PSP_V450_CORE3_COPY
                    if(active119&&!buffered117->copy_worker339_active())if(FILE* f450=std::fopen(PSP_REPORT_ROOT "/v450-core3-copy.flag","rb")){
                        const int c=std::fgetc(f450);std::fclose(f450);
#ifdef PSP_V482_ADAPTIVE_CORE3
                        if(c=='P'||c=='B'||c=='D'){
                            psp::v450::mode=c=='D'?psp::v450::Mode::Adaptive:c=='B'?psp::v450::Mode::Wide:psp::v450::Mode::Legacy;
#elif defined(PSP_V452_CORE3_HALF)
                        if(c=='P'||c=='B'||c=='H'){
                            psp::v450::mode=c=='H'?psp::v450::Mode::Half:c=='B'?psp::v450::Mode::Wide:psp::v450::Mode::Legacy;
#else
                        if(c=='P'||c=='B'){
                            psp::v450::mode=c=='B'?psp::v450::Mode::Wide:psp::v450::Mode::Legacy;
#endif
                            psp::v450::active=psp::v450::worker.start()&&buffered117->set_audio_copy342(
                                [](auto fn,auto arg){return psp::v450::worker.submit(fn,arg);},
                                [](){psp::v450::worker.wait();});
                        }
                        write_boot_report("v450-core3-start",("mode="+std::to_string(unsigned(psp::v450::mode))+" active="+std::to_string(psp::v450::active)+" result="+std::to_string(psp::v450::worker.result())).c_str());
#ifdef PSP_V451_CORE3_PROBE
                        write_boot_report("v451-homebrew-detection",("hbl="+std::to_string(psp::v450::hbl_detected)+" standard_thread_api=1 permission_bypass=0").c_str());
#endif

                    }
                    if(!psp::v450::active)
#endif
                    if(active119)if(FILE* f342=std::fopen(PSP_REPORT_ROOT "/v342-audio-copy.flag","rb")){
                        std::fclose(f342);bool isnew342=false;
                        const bool active342=!buffered117->copy_worker339_active()&&
                            R_SUCCEEDED(APT_CheckNew3DS(&isnew342))&&isnew342&&audio_output.enable_copy342()&&
                            buffered117->set_audio_copy342(
                                [&audio_output](auto fn,auto arg){return audio_output.submit_copy342(fn,arg);},
                                [&audio_output](){audio_output.wait_copy342();});
                        write_boot_report("v342-audio-copy",active342?"active=1 existing_audio_thread=1 audio_first=1 helper_max=262144":"active=0 serial seal retained");
                    }
#ifdef PSP_V126_FRAMEBUFFER_AUTHORITY
                    if(active119)if(FILE* authority126=std::fopen(PSP_REPORT_ROOT "/v126-framebuffer-authority.flag","rb")){
                        std::fclose(authority126);
                        buffered117->set_framebuffer_authority([gpu30](auto address){return gpu30->v126_framebuffer_current(address);});
                        write_boot_report("v126-framebuffer-authority","Owner-only existing GPU-current targets omit redundant EDRAM snapshot; absent/dirty/busy targets retain full capture.");
                    }
#endif
                    if(active119)if(FILE* pump129=std::fopen(PSP_REPORT_ROOT "/v129-pump-overlap.flag","rb")){
                        std::fclose(pump129);buffered117->set_pump_overlap(true);
                        write_boot_report("v129-pump-overlap","Complete sealed worker job survives GE pump exit; real guest sync, presentation and VRAM writes still fence.");
                    }
                    if(active119)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v325-layout.flag","rb")){
                        std::fclose(f);buffered117->set_layout325(true);
                        write_boot_report("v325-layout","active=1");
                    }
                    if(active119)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v326-range.flag","rb")){
                        std::fclose(f);buffered117->set_span326(true);
                        write_boot_report("v326-range","active=1");
                    }
                    if(active119)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v328-deferred-footprint.flag","rb")){
                        std::fclose(f);buffered117->set_deferred328(true);
                        write_boot_report("v328-deferred-footprint","active=1");
                    }
                    if(active119)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v335-premerge.flag","rb")){
                        const auto c=std::fgetc(f);std::fclose(f);
                        const unsigned depth=c=='2'?2u:1u;buffered117->set_premerge335(depth);
                        write_boot_report("v335-premerge",("depth="+std::to_string(depth)).c_str());
                    }
                    if(active119)if(FILE* align132=std::fopen(PSP_REPORT_ROOT "/v132-aligned-copy.flag","rb")){
                        std::fclose(align132);buffered117->set_aligned_copy(true);
                        write_boot_report("v132-aligned-copy","Exact contiguous guest snapshot copy with matching source/destination 32-byte alignment.");
                    }
#ifdef PSP_V256_TEXTURE_TOKENS
                    if(active119){
                        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v256-token-audit.flag","rb")){
                            std::fclose(f);buffered117->set_tokens256(true);
                            write_boot_report("v256-texture-tokens","Audit exact recycled snapshot interval texture identity.");
                        }else if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v256-token-proof.flag","rb")){
                            std::fclose(f);buffered117->set_tokens256(false);
                            write_boot_report("v256-texture-tokens","Exact verified recycled snapshot texture identity.");
                        }
                    }
                    if(active119)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v262-equal128.flag","rb")){
                        std::fclose(f);buffered117->set_fast_equal262();
                        write_boot_report("v262-equal128","Exact 128-byte ARM11 equality loop for original interval tokens.");
                    }
#ifdef PSP_V257_GEOMETRY_TOKENS
                    if(active119)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v257-geometry-token.flag","rb")){
                        std::fclose(f);buffered117->set_geometry_tokens257();
                        write_boot_report("v257-geometry-tokens","Exact original vertex source tokens; same immutable snapshot proof.");
                    }
#endif
#ifdef PSP_V257_GEOMETRY_TOKENS
                    if(active119)if(FILE* f370=std::fopen(PSP_REPORT_ROOT "/v370-local-job-token.flag","rb")){
                        const int c=std::fgetc(f370);std::fclose(f370);
                        if((c=='A'||c=='P')&&buffered117->set_local370(c=='A'?1u:2u))
                            write_boot_report("v370-local-job-token","Exact immutable job scope; no cross-job proof or owner compare.");
                    }
#endif
#endif
                    if(active119)if(FILE* owner135=std::fopen(PSP_REPORT_ROOT "/v135-owner-profile.flag","rb")){
                        std::fclose(owner135);buffered117->set_owner_profile(true);
                        write_boot_report("v135-owner-profile","Diagnostic sampled owner snapshot footprint/record costs; not throughput ranking.");
                    }
                    if(active119)if(FILE* cover255=std::fopen(PSP_REPORT_ROOT "/v255-cover-proof.flag","rb")){
                        std::fclose(cover255);buffered117->set_cover255(true);
                        write_boot_report("v255-cover-proof","Exact already-covered physical intervals within current immutable plan.");
                    }
                    if(active119)if(FILE* fast254=std::fopen(PSP_REPORT_ROOT "/v254-index-extrema.flag","rb")){
                        std::fclose(fast254);buffered117->set_index_extrema254(true);
                        write_boot_report("v254-index-extrema","Exact ARM11 parallel-byte/halfword extrema for validated original index spans.");
                    }
                    if(active119)if(FILE* memo136=std::fopen(PSP_REPORT_ROOT "/v136-index-range-memo.flag","rb")){
                        std::fclose(memo136);buffered117->set_index_memo(true);
                        write_boot_report("v136-index-range-memo","Exact index span reuse within one read-only GE plan only.");
                    }
                    if(active119)if(FILE* tape140=std::fopen(PSP_REPORT_ROOT "/v140-compact-state.flag","rb")){
                        std::fclose(tape140);buffered117->set_compact_state(true);
                        write_boot_report("v140-compact-state","Exact per-list original GE register state deltas; worker restores every byte before drawing.");
                    }
#ifdef PSP_V184_SPLIT_STATE
#if defined(PSP_V250_GROUP_TAPE)
                    if(active119){
                        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v250-group-audit.flag","rb")){
                            std::fclose(f);buffered117->set_split_state(true);
                            write_boot_report("v250-group-tape","Audit exact original changed raw and six independent tail groups");
                        }else if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v250-group-proof.flag","rb")){
                            std::fclose(f);buffered117->set_split_state(false);
                            write_boot_report("v250-group-tape","Exact changed raw and independent tail groups");
                        }
                        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v336-group-count.flag","rb")){
                            std::fclose(f);buffered117->set_group_fast336(true);
                            write_boot_report("v336-group-count","active=1");
                        }
                    }
#elif defined(PSP_V246_PACKED_TAPE)
                    if(active119){
                        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v246-packed-audit.flag","rb")){
                            std::fclose(f);buffered117->set_split_state(true);
                            write_boot_report("v246-packed-tape","Audit exact original GE packed dirty groups and tail");
                        }else if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v246-packed-proof.flag","rb")){
                            std::fclose(f);buffered117->set_split_state(false);
                            write_boot_report("v246-packed-tape","Exact packed dirty raw register groups and immutable tail");
                        }
                    }
#elif defined(PSP_V224_VERSION_TAPE)
                    if(active119){
                        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v224-version-audit.flag","rb")){
                            std::fclose(f);buffered117->set_split_state(true);
                            write_boot_report("v224-version-tape","Audit exact full reconstructed GE state before every reuse");
                        }else if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v224-version-proof.flag","rb")){
                            std::fclose(f);buffered117->set_split_state(false);
                            write_boot_report("v224-version-tape","Exact verified original change token and raw unversioned words");
                        }
                    }
#else
                    if(active119)if(FILE* split184=std::fopen(PSP_REPORT_ROOT "/v184-split-state.flag","rb")){
                        std::fclose(split184);
                        bool audit184=false;
                        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v184-split-audit.flag","rb")){std::fclose(f);audit184=true;}
                        buffered117->set_split_state(audit184);
                        write_boot_report("v184-split-state",audit184?"Audit every same-serial immutable tail, exact comparison fallback.":"GE-proven matrix/palette serial; full raw registers retained.");
                    }
#endif
#endif
                    if(active119)if(FILE* f165=std::fopen(PSP_REPORT_ROOT "/v165-parallel-seal.flag","rb")){
                        std::fclose(f165);buffered117->set_parallel_seal(true);
                        write_boot_report("v165-parallel-seal","Idle worker copies disjoint snapshot partition before guest resumes.");
                    }
                    if(active119)if(FILE* f212=std::fopen(PSP_REPORT_ROOT "/v212-compare-copy.flag","rb")){
                        const int mode=std::fgetc(f212);std::fclose(f212);
                        buffered117->set_compare_copy(mode=='B'?psp::v212::Mode::PageFast:mode=='A'?psp::v212::Mode::WholeFast:mode=='P'?psp::v212::Mode::Page:psp::v212::Mode::Whole);
                        write_boot_report("v212-compare-copy",mode=='P'?"Exact 4096-byte recycled snapshot comparison":"Exact complete range recycled snapshot comparison");
                        if(mode=='A'||mode=='B')write_boot_report("v228-compare-copy",mode=='A'?"Exact ARM equality whole range":"Exact ARM equality 4096-byte pages");
                    }
                    if(active119)if(FILE* f166=std::fopen(PSP_REPORT_ROOT "/v166-raw-copy.flag","rb")){
                        std::fclose(f166);buffered117->set_raw_copy(true);
                        write_boot_report("v166-raw-copy","Exact raw contiguous pointer copy, original copy_out fallback.");
                    }
                    if(active119)if(FILE* f148=std::fopen(PSP_REPORT_ROOT "/v148-snapshot-read-cursor.flag","rb")){
                        std::fclose(f148);buffered117->set_range_cursor(true);
                        write_boot_report("v148-snapshot-read-cursor","Exact binding-local two-range immutable cursor.");
                    }
                    if(active119)if(FILE* f144=std::fopen(PSP_REPORT_ROOT "/v144-footprint-cache.flag","rb")){
                        std::fclose(f144);buffered117->set_footprint_cache(true);
                        write_boot_report("v144-footprint-cache","Exact pure layout/texture descriptor cache and plan-local captured spans.");
                    }
                    if(snapshot_full_requested&&active119){
                        snapshot_full_active=true;buffered117->set_enabled(true);
                        write_boot_report("v133-all-gameplay","Experimental original-only snapshot worker active for entire session, not replay-window limited.");
                    }
                    write_boot_report("v119-snapshot-worker",active119?"Dedicated worker started; immutable read-only jobs.":"Worker unavailable; synchronous snapshot fallback.");
                }
#endif
                kernel.ge().set_renderer(std::move(buffered117));
                write_boot_report("v117-snapshot-replay","Diagnostic: direct renderer reads sealed original data during first playable area and combat.");
            }else
#endif
            kernel.ge().set_renderer(std::move(native));
            runtime.memory().vram_write_observer=[gpu30
#ifdef PSP_V119_SNAPSHOT_WORKER
                ,snapshot117
#endif
            ](std::uint32_t address,std::size_t bytes) {
#ifdef PSP_V119_SNAPSHOT_WORKER
                // Snapshot bytes are independent of owner memory. Renderer
                // target bookkeeping still belongs to a single thread.
                if(snapshot117&&snapshot117->async_active())snapshot117->drain_for_vram_write();
#endif
                gpu30->note_cpu_write(address,bytes);
            };
            write_boot_report("v30-direct-gpu","Direct GE to PICA200 targets; no CPU shadow raster. Experimental: guest EDRAM readback is not complete.");
        } else
#endif
        {
#if defined(PSP_GENERIC_ISO_LAUNCHER) && !defined(PSP_GENERIC_AOT_PICA200)
        // Keep actual PSP GE rasterization and scan out its display buffer.
        // Avoid constructing a second scene or hashing textures again.
        ben10::register_psp_hle_modules(runtime, kernel, nullptr, nullptr, nullptr, nullptr,
            ge_context.ge_worker_hooks);
#else
#ifdef PSP_GE_V23
        bool scanout_only=false;
        if (FILE *flag=std::fopen(PSP_REPORT_ROOT "/ge-scanout-only.flag","rb")) {
            std::fclose(flag);scanout_only=true;
        }
        write_boot_report("ge-v23-profile",scanout_only?"Authoritative EDRAM only; native duplicate submission disabled.":"Hybrid authoritative EDRAM plus PICA200.",&ge_context);
        if(scanout_only) {
            ben10::register_psp_hle_modules(runtime,kernel,nullptr,nullptr,nullptr,nullptr,ge_context.ge_worker_hooks);
        } else
#endif
        if (!ben10::register_psp_hle_modules_citro3d(runtime, kernel, ge_context))
            throw std::runtime_error("Could not register the Ben 10 GE-to-PICA200 HLE renderer.");
#endif
        }
        write_boot_report("hle-registration-complete", "PSP HLE modules and GE-to-PICA200 renderer registered.", &ge_context);
        ge_context.ge_worker_active = g_ge_worker_started;
        static p3p3ds::Interpreter interpreter;
        p3p3ds::install_interpreter_fallback(&interpreter);
#if defined(PSP_GENERIC_ISO_LAUNCHER) && !defined(PSP_GENERIC_AOT)
        write_boot_report("interpreter-ready", "Allegrex interpreter with runtime ELF import bindings ready.", &ge_context);
#else
        write_boot_report("interpreter-ready", "AOT function table and Allegrex interpreter fallback are ready.", &ge_context);
#endif

        std::uint64_t previous_vblank_ms = osGetTime();
#ifndef PSP_GENERIC_ISO_LAUNCHER
        if (!poe_ge_c3d_begin_frame(&renderer, target)) throw std::runtime_error("Could not begin the first PICA200 frame.");
        C3D_RenderTargetClear(target, C3D_CLEAR_ALL, kGeOutputClearColor, 0);
        write_boot_report("first-frame-ready", "Citro3D target and first PICA200 frame are ready.", &ge_context);

        // Mandatory hardware proof: submit one known screen-space triangle before
        // guest execution. This isolates Citro3D/PICA200/presentation from PSP GE,
        // AOT execution, textures, and game-specific state.
        write_boot_report("diagnostic-triangle-starting",
            "Submitting a known cyan triangle directly through Citro3D.");
        poe_ge_c3d_draw_diagnostic_triangle(&renderer);
        write_boot_report("diagnostic-triangle-queued",
            "Known diagnostic triangle was written to the PICA200 vertex buffer.");
        if (!poe_ge_c3d_end_frame(&renderer))
            throw std::runtime_error("Could not submit the direct PICA200 diagnostic triangle.");
        write_boot_report("diagnostic-frame-submitted",
            "Direct PICA200 diagnostic triangle frame submitted for top-screen presentation.", &ge_context);
#endif

        ben10::PspDisplayPresenter presenter;
        auto present_guest=[&](const p3p3ds::hle::DisplayFramebufInfo &info) {
#ifdef PSP_GE_V30
            if(gpu30) {
                const auto &stats=gpu30->gpu_stats();
                const auto prev_gpu=stats.gpu_presents,prev_cpu=stats.cpu_presents;
                // Invalid descriptors must never reach the backend's raw upload.
                if(!info.active || !info.topaddr || info.mode!=0 || info.width!=480 || info.height!=272 ||
                    info.bufferwidth<480 || info.bufferwidth>2048 || info.bufferwidth%64 ||
                    info.pixelformat<0 || info.pixelformat>3 ||
                    !runtime.memory().contains(info.topaddr,static_cast<std::size_t>(info.bufferwidth)*272u*(info.pixelformat==3?4u:2u))) {
                    ++presenter.preserved_frames;return ben10::PspPresentationResult::preserved;
                }
                gpu30->present(runtime.memory(),info);
                if(stats.gpu_presents>prev_gpu) {++presenter.gpu_frames;return ben10::PspPresentationResult::gpu;}
                if(stats.cpu_presents>prev_cpu) {++presenter.scanout_frames;return ben10::PspPresentationResult::scanout;}
                ++presenter.preserved_frames;return ben10::PspPresentationResult::preserved;
            }
#endif
            return presenter.present(ge_context,target,runtime.memory(),info,kGeOutputClearColor);
        };

#ifdef PSP_GENERIC_ISO_LAUNCHER
        std::uint64_t guest_vblanks = 0;
#ifdef PSP_GE_V30

#ifdef PSP_V788_HUD_TRACE
        bool hud788_trace=false;
        unsigned hud788_index=0;
        constexpr std::array<std::uint64_t,6> hud788_frames{4200,4800,6600,7200,8400,9120};
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(auto*f=std::fopen(PSP_REPORT_ROOT "/v788-hud-trace.flag","rb")){hud788_trace=true;std::fclose(f);}
#endif
        bool framehash501=false;
        std::uint64_t next_hash501=7200;
        unsigned hashes501=0,hash_failures501=0;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v501-frame-hash.flag","rb")){
            framehash501=std::fgetc(f)=='P';std::fclose(f);
        }
#endif
#ifdef PSP_GE_V32
        // Optional reproducible guest-clock stop, only when a diagnostic file exists.
        unsigned v32_stop_vblank=0;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v32-qa-stop-vblank.txt","rb")){
            unsigned limit=0;
            unsigned max_limit=20000;
#ifdef PSP_V474_WAD_PROBE
            if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
                if(FILE* soak=std::fopen(PSP_REPORT_ROOT "/v474-soak.flag","rb")){std::fclose(soak);max_limit=36000;}
            }
#endif
            if(std::fscanf(f,"%u",&limit)==1 && limit>=120 && limit<=max_limit) v32_stop_vblank=limit;
            std::fclose(f);
        }
#endif
        std::uint32_t perf_last_video_frames=0;
#ifdef PSP_GE_V46
        psp::v41::profile.time_ge=true;
        auto last_ge_ns=psp::v41::profile.ge_ns;
        std::uint64_t last_flip=0,slow_flips=0,total_flips=0,max_flip_us=0;
        psp::v492::Budget budget492;
        bool measure492=false;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v492-frame-budget.flag","rb")){measure492=std::fgetc(f)=='P';std::fclose(f);}
        std::uint64_t last_present_count=0;
#ifdef PSP_V64_PARALLEL_PACK
        psp::v64::FlipHistogram flip64;
#endif
#endif
        std::uint64_t perf_last_ms=osGetTime(), perf_last_vblank=0, perf_last_presented=0;
        constexpr std::uint64_t host_vblank_ticks=268111856ull/60u;
        std::uint64_t perf_last_callback_end=svcGetSystemTick();
        std::uint64_t perf_guest_ticks=0, perf_ge_ticks=0, perf_present_ticks=0;
        std::uint64_t perf_wait_ticks=0, perf_wait_skipped=0, perf_samples=0;
        if (FILE *flag=std::fopen(PSP_REPORT_ROOT "/report-live.flag","rb")) {
            std::fclose(flag);
            perf_report_live=true;
        }
        write_boot_report("perf-report-policy", perf_report_live ?
            "Live SD logging enabled by flag; use only to diagnose hangs." :
            "Gameplay samples buffered in RAM, flushed on clean exit (START+SELECT).");
#ifdef PSP_GE_V48
        psp::v48::Pacer pacer48;
#endif
        bool legacy_pacing=false;
        if (FILE *flag=std::fopen(PSP_REPORT_ROOT "/frame-pacing-legacy.flag","rb")) {
            std::fclose(flag);
            legacy_pacing=true;
        }
#ifdef PSP_V72_NATIVE_PACING
        write_boot_report("v72-pacing-profile",legacy_pacing ? "Legacy host wait on every callback." : "Late preserved frames may skip the redundant host wait; real scanout and early callbacks still wait.");
#endif
        write_boot_report("frame-pacing-profile", legacy_pacing ?
            "Legacy host VBlank waits enabled; timed callback stages enabled." :
            "Skip redundant host VBlank wait only after a late successful PICA200 frame; timed callback stages enabled.");
#endif
#if defined(PSP_GE_V28) && defined(PSP_GENERIC_ISO_LAUNCHER)
        ben10::v28::Progress progress28;
        bool stall524=false;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v524-stall-scheduler.flag","rb")){const bool req=std::fgetc(f)=='P';std::fclose(f);if(req){stall524=kernel.threads().enable_stall524();progress28.enabled=true;}}
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v28-stall-diagnostics.flag","rb")){
            std::fclose(flag);progress28.enabled=true;
        }
#endif
#ifdef PSP_V263_EXCLUSIVE_PROFILE
        bool combat263=false,long350=false;
        unsigned begin263=6720u,end263=7200u;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v263-native-combat-profile.flag","rb")){
            std::fclose(f);combat263=v32_stop_vblank==7200u;
            write_boot_report("v263-profile",combat263?"Armed exact combat-only native exclusive samples":"Refused: requires exact 7200 stop");
        }
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v350-native-long.flag","rb")){
            std::fclose(f);
            long350=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            if(long350){combat263=true;begin263=7200u;end263=12000u;}
            write_boot_report("v350-native-window",long350?"active=1 start=7200 end=12000":"active=0 original identity/window refused");
        }
#endif
#ifdef PSP_V270_HLE_PROFILE
        bool combat270=false,active270=false,complete270=false,long341=false;
        std::uint32_t begin270=6720u,finish270=7200u;
        std::uint64_t start270=0,end270=0;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v270-hle-combat-profile.flag","rb")){
            std::fclose(f);combat270=v32_stop_vblank==7200u && runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            write_boot_report("v270-hle-profile",combat270?"Armed original HLE inclusive raw tick profile 6720..7200":"Refused original profile");
        }
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v341-hle-long.flag","rb")){
            std::fclose(f);
            long341=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            if(long341){combat270=true;begin270=7200u;finish270=12000u;}
            write_boot_report("v341-hle-window",long341?"active=1 start=7200 end=12000":"active=0 original identity/window refused");
        }
#endif
#ifdef PSP_V289_DISPLAY_PROFILE
        bool combat289=false;
        std::uint32_t begin289=6720u,finish289=7200u;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v289-display-phase-profile.flag","rb")){
            std::fclose(f);combat289=v32_stop_vblank==7200u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            write_boot_report("v289-display-profile",combat289?"Armed original direct display wait/host callback phases":"Refused profile");
        }
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v345-display-long.flag","rb")){
            std::fclose(f);
            const bool long345=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            if(long345){combat289=true;begin289=7200u;finish289=12000u;}
            write_boot_report("v345-289-window",long345?"active=1 start=7200 end=12000":"active=0 original identity/window refused");
        }
#endif
#ifdef PSP_V288_CLOCK_PROFILE
        bool combat288=false;
        std::uint32_t begin288=6720u,finish288=7200u;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v288-clock-phase-profile.flag","rb")){
            std::fclose(f);combat288=v32_stop_vblank==7200u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            write_boot_report("v288-clock-profile",combat288?"Armed exact original combat raw-tick post-import phase diagnostic":"Refused profile");
        }
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v345-display-long.flag","rb")){
            std::fclose(f);
            const bool long345=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            if(long345){combat288=true;begin288=7200u;finish288=12000u;}
            write_boot_report("v345-288-window",long345?"active=1 start=7200 end=12000":"active=0 original identity/window refused");
        }
#endif
#ifdef PSP_V293_QA_LOG
        bool long351=false;
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"&&v32_stop_vblank==12000u){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v351-qa-long.flag","rb")){
                std::fclose(f);long351=true;psp::v293::begin351=7200u;psp::v293::end351=12000u;
                write_boot_report("v351-qa-window","active=1 start=7200 end=12000");
            }
        }
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee" && (v32_stop_vblank==7200u||long351)){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v293-log-profile.flag","rb")){std::fclose(f);psp::v293::profile=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v293-buffer-input.flag","rb")){std::fclose(f);psp::v293::buffer_input=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v293-buffer-report.flag","rb")){std::fclose(f);psp::v293::buffer_report=true;}
        }
#endif
#ifdef PSP_V291_PRIM_FAST
        psp::v291::enabled=false;psp::v291::fast_prims=0;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v291-prim-fast.flag","rb")){
            std::fclose(f);psp::v291::enabled=runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            write_boot_report("v291-prim-fast",psp::v291::enabled?"Original GE PRIM specialized dispatch armed":"Refused original boot SHA");
        }
#endif
#ifdef PSP_V395_OWNER_TIME
        bool owner395=false;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v395-owner-time.flag","rb")){
            std::fclose(f);owner395=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            write_boot_report("v395-owner-profile",owner395?"Armed original 7200..12000 exclusive owner timing":"Refused original identity/window");
        }
#endif
#ifdef PSP_V396_NATIVE_FULL
        bool full396=false;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v396-native-full.flag","rb")){
            std::fclose(f);full396=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            write_boot_report("v396-native-profile",full396?"Armed original full-native 7200..12000 sampling":"Refused original identity/window");
        }
#endif
#ifdef PSP_V398_BLOCK_PROFILE
        bool block398=false;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v398-block-profile.flag","rb")){
            std::fclose(f);block398=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            write_boot_report("v398-block-profile",block398?"Armed original hot unit31 blocks 7200..12000":"Refused original identity/window");
        }
#endif
#ifdef PSP_V400_VFPU_COPY
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v399-vfpu-quad.flag","rb")){std::fclose(f);psp::v399::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v400-copy-loop.flag","rb")){std::fclose(f);psp::v400::enabled=true;}
        }
#endif
#ifdef PSP_V402_DIRECT_MATRIX
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v399-vfpu-quad.flag","rb")){std::fclose(f);psp::v399::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v400-copy-loop.flag","rb")){std::fclose(f);psp::v400::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v402-direct-matrix.flag","rb")){std::fclose(f);psp::v402::enabled=true;}
        }
#endif
#ifdef PSP_V403_FORWARD
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v399-vfpu-quad.flag","rb")){std::fclose(f);psp::v399::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v400-copy-loop.flag","rb")){std::fclose(f);psp::v400::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v402-direct-matrix.flag","rb")){std::fclose(f);psp::v402::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v403-forward.flag","rb")){std::fclose(f);psp::v403::enabled=true;}
        }
#endif
#ifdef PSP_V408_COMBINED
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v399-vfpu-quad.flag","rb")){std::fclose(f);psp::v399::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v400-copy-loop.flag","rb")){std::fclose(f);psp::v400::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v403-forward.flag","rb")){std::fclose(f);psp::v403::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v397-trans-leaf.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='P')psp::v397::mode=psp::v397::Mode::Fast;else if(m=='C')psp::v397::mode=psp::v397::Mode::Count;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v401-local-returns.flag","rb")){std::fclose(f);psp::v401::enabled=true;}
        }
#endif
#ifdef PSP_V411_PAIR_STACK
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v399-vfpu-quad.flag","rb")){std::fclose(f);psp::v399::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v400-copy-loop.flag","rb")){std::fclose(f);psp::v400::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v403-forward.flag","rb")){std::fclose(f);psp::v403::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v411-stack.flag","rb")){std::fclose(f);psp::v411::stack=true;}
        }
#endif
#ifdef PSP_V406_MATRIX_AUDIT
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v399-vfpu-quad.flag","rb")){std::fclose(f);psp::v399::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v400-copy-loop.flag","rb")){std::fclose(f);psp::v400::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v403-forward.flag","rb")){std::fclose(f);psp::v403::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v406-matrix-audit.flag","rb")){std::fclose(f);psp::v406::enabled=true;}
        }
#endif
#ifdef PSP_V413_MATRIX_CACHE
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v399-vfpu-quad.flag","rb")){std::fclose(f);psp::v399::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v400-copy-loop.flag","rb")){std::fclose(f);psp::v400::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v403-forward.flag","rb")){std::fclose(f);psp::v403::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v413-matrix-cache.flag","rb")){int m=std::fgetc(f);std::fclose(f);psp::v413::mode=m=='L'?1u:m=='P'?2u:0u;}
        }
#endif
#ifdef PSP_V415_COMBINED
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v399-vfpu-quad.flag","rb")){std::fclose(f);psp::v399::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v400-copy-loop.flag","rb")){std::fclose(f);psp::v400::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v403-forward.flag","rb")){std::fclose(f);psp::v403::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v397-trans-leaf.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='P')psp::v397::mode=psp::v397::Mode::Fast;else if(m=='C')psp::v397::mode=psp::v397::Mode::Count;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v401-local-returns.flag","rb")){std::fclose(f);psp::v401::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v415-return49.flag","rb")){std::fclose(f);psp::v415::enabled=true;}
        }
#endif
#ifdef PSP_V416_COMBINED
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v399-vfpu-quad.flag","rb")){std::fclose(f);psp::v399::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v400-copy-loop.flag","rb")){std::fclose(f);psp::v400::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v403-forward.flag","rb")){std::fclose(f);psp::v403::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v397-trans-leaf.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='P')psp::v397::mode=psp::v397::Mode::Fast;else if(m=='C')psp::v397::mode=psp::v397::Mode::Count;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v401-local-returns.flag","rb")){std::fclose(f);psp::v401::enabled=true;}
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v416-hot-clone49.flag","rb")){std::fclose(f);psp::v416::enabled=true;}
        }
#endif
#ifdef PSP_V418_GENERIC_MEMORY
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v418-hle-memory.flag","rb")){std::fclose(f);psp::v418::enabled=true;}
#endif
#ifdef PSP_V419_SAS_STABLE
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v419-sas-stable.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='A')psp::v419::mode=psp::v419::Mode::Audit;else if(m=='P')psp::v419::mode=psp::v419::Mode::Fast;}
        }
#endif
#ifdef PSP_V420_VAG_CACHE
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v420-vag-cache.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='A')psp::v420::mode=psp::v420::Mode::Audit;else if(m=='P')psp::v420::mode=psp::v420::Mode::Fast;}
        }
#endif
#ifdef PSP_V421_SAS_PITCH
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v421-sas-pitch.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='A')psp::v421::mode=psp::v421::Mode::Audit;else if(m=='P')psp::v421::mode=psp::v421::Mode::Fast;}
        }
#endif
#ifdef PSP_V445_GE_PACK
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v445-ge-pack.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='A')psp::v445::mode=psp::v445::Mode::Audit;else if(m=='P')psp::v445::mode=psp::v445::Mode::Fast;}
#ifdef PSP_V449_GE_BURST
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v449-ge-burst.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='A')psp::v449::mode=psp::v449::Mode::Audit;else if(m=='P')psp::v449::mode=psp::v449::Mode::Fast;}
#endif

#endif
#ifdef PSP_V423_VAG_BLOCK
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v423-vag-block.flag","rb")){std::fclose(f);psp::v423::enabled=true;}
#endif
#ifdef PSP_V424_VAG_LEVEL
        if(psp::v423::enabled)
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v424-vag-level.flag","rb")){std::fclose(f);psp::v424::enabled=true;}
#endif
#ifdef PSP_V422_SAS_OUTPUT
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v422-sas-output.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='A')psp::v422::mode=psp::v422::Mode::Audit;else if(m=='P')psp::v422::mode=psp::v422::Mode::Fast;}
        }
#endif
#ifdef PSP_V425_VAG_DSP
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v425-vag-dsp.flag","rb")){std::fclose(f);psp::v425::enabled=true;}
#endif
#ifdef PSP_V428_SNAPSHOT_LOOKUP
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v428-snapshot-lookup.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='A')psp::v428::mode=psp::v428::Mode::Audit;else if(m=='P')psp::v428::mode=psp::v428::Mode::Fast;}
#endif
#ifdef PSP_V429_SNAPSHOT_ADD
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v429-snapshot-add.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='A')psp::v429::mode=psp::v429::Mode::Audit;else if(m=='P')psp::v429::mode=psp::v429::Mode::Fast;}
#endif
#ifdef PSP_V431_BLOCK_PROFILE
        bool block431=false;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v431-block-profile.flag","rb")){
            std::fclose(f);block431=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            write_boot_report("v431-block-profile",block431?"Armed original hot unit24 blocks 7200..12000":"Refused original identity/window");
        }
#endif
#ifdef PSP_V432_UNIT24_SPAN
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v432-unit24-span.flag","rb")){std::fclose(f);psp::v432::enabled=true;}
#endif
#ifdef PSP_V433_UNIT24_COMBINED
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v433-unit24-span.flag","rb")){std::fclose(f);psp::v433::enabled=true;}
#endif
#ifdef PSP_V434_BLOCK_PROFILE
        bool block431=false;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v434-block-profile.flag","rb")){
            std::fclose(f);block431=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            write_boot_report("v434-block-profile",block431?"Armed original hot AOT four targets blocks 7200..12000":"Refused original identity/window");
        }
#endif
#ifdef PSP_V436_UNIT0_LOOP
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v436-unit0-loop.flag","rb")){std::fclose(f);psp::v436::enabled=true;}
#endif
#ifdef PSP_V437_HOT_SPAN
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v437-hot-span.flag","rb")){std::fclose(f);psp::v437::enabled=true;}
#endif
#ifdef PSP_V435_BLOCK_PROFILE
        bool block435=false;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v435-block-profile.flag","rb")){
            std::fclose(f);block435=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            write_boot_report("v435-block-profile",block435?"Armed original hot merged unit16 blocks 7200..12000":"Refused original identity/window");
        }
#endif
#ifdef PSP_V438_VM_DISPATCH
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v438-vm-dispatch.flag","rb")){std::fclose(f);psp::v438::enabled=true;}
#endif
#ifdef PSP_V439_VM_CENSUS
        bool census439=false;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v439-vm-census.flag","rb")){
            std::fclose(f);census439=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
        }
#endif
#ifdef PSP_V440_VM_DENSE
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v440-vm-dense.flag","rb")){std::fclose(f);psp::v440::enabled=true;}
#endif
#ifdef PSP_V441_PARALLEL_BURST
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee")
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v441-parallel-burst.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='A')psp::v441::mode=psp::v441::Mode::Audit;else if(m=='P')psp::v441::mode=psp::v441::Mode::Fast;}
#ifdef PSP_V443_BALANCED_BURST
#ifdef PSP_V448_INDEX_ONLY
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v443-parallel-balance.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='I')psp::v443::mode=psp::v443::Mode::Index;}
            write_boot_report("v448-index-only","Legacy bounded V441 split; no larger balance mode allowed");
#else
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v443-parallel-balance.flag","rb")){int m=std::fgetc(f);std::fclose(f);if(m=='B')psp::v443::mode=psp::v443::Mode::Balance;else if(m=='I')psp::v443::mode=psp::v443::Mode::Index;else if(m=='P')psp::v443::mode=psp::v443::Mode::Both;}
#endif
#endif
#endif
#ifdef PSP_V444_BLOCK_PROFILE
        bool block444=false;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v444-block-profile.flag","rb")){
            std::fclose(f);block444=v32_stop_vblank==12000u&&runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee";
            write_boot_report("v444-block-profile",block444?"Armed original hot unit49 blocks 7200..12000":"Refused original identity/window");
        }
#endif
        bool combat_profile244=false;
#if defined(PSP_GE_V24) && defined(PSP_GE_V34) && defined(PSP_GE_V41) && defined(PSP_GE_V32) && defined(PSP_GENERIC_ISO_LAUNCHER)
        if(FILE* flag=std::fopen(PSP_REPORT_ROOT "/v244-combat-profile.flag","rb")){
            std::fclose(flag);combat_profile244=v32_stop_vblank==7200u;
            write_boot_report("v244-combat-profile",combat_profile244?"Armed original matched combat window 6720..7200":"Refused: requires exact 7200 replay stop");
        }
#endif
        kernel.display().on_vblank = [&](const p3p3ds::hle::DisplayFramebufInfo &info) {
#ifdef PSP_V395_OWNER_TIME
    psp::v395::Scope scope395(psp::v395::Category::Display);
#endif
#ifdef PSP_GENERIC_ISO_LAUNCHER
            const auto callback_begin=svcGetSystemTick();
            perf_guest_ticks+=callback_begin-perf_last_callback_end;
            ++guest_vblanks;
#ifdef PSP_V444_BLOCK_PROFILE
            if(block444&&guest_vblanks==7200u)psp::v444::start([]()noexcept->std::uint64_t{return svcGetSystemTick();});
            if(block444&&guest_vblanks==12000u)psp::v444::stop();
#endif
#ifdef PSP_V439_VM_CENSUS
            if(census439&&guest_vblanks==7200u)psp::v439::active=true;
            if(census439&&guest_vblanks==12000u)psp::v439::active=false;
#endif
#ifdef PSP_V435_BLOCK_PROFILE
            if(block435&&guest_vblanks==7200u)psp::v435::start([]()noexcept->std::uint64_t{return svcGetSystemTick();});
            if(block435&&guest_vblanks==12000u)psp::v435::stop();
#endif
#ifdef PSP_V434_BLOCK_PROFILE
            if(block431&&guest_vblanks==7200u)psp::v434::start([]()noexcept->std::uint64_t{return svcGetSystemTick();});
            if(block431&&guest_vblanks==12000u)psp::v434::stop();
#endif
#ifdef PSP_V431_BLOCK_PROFILE
            if(block431&&guest_vblanks==7200u)psp::v431::start([]()noexcept->std::uint64_t{return svcGetSystemTick();});
            if(block431&&guest_vblanks==12000u)psp::v431::stop();
#endif
#ifdef PSP_V398_BLOCK_PROFILE
            if(block398&&guest_vblanks==7200u)psp::v398::start([]()noexcept->std::uint64_t{return svcGetSystemTick();});
            if(block398&&guest_vblanks==12000u)psp::v398::stop();
#endif
#ifdef PSP_V396_NATIVE_FULL
            if(full396&&guest_vblanks==7200u)psp::v396::start([]()noexcept->std::uint64_t{return svcGetSystemTick();});
            if(full396&&guest_vblanks==12000u)psp::v396::stop();
#endif
#ifdef PSP_V395_OWNER_TIME
            if(owner395&&guest_vblanks==7200u){psp::v395::owner.begin_window([]()noexcept->std::uint64_t{return svcGetSystemTick();});for(unsigned i=0;i<64;++i)psp::v395::owner.calibrate();}
            if(owner395&&guest_vblanks==12000u)psp::v395::owner.end_window();
#endif
#ifdef PSP_V360_GE_PROFILE
            if(psp::v360::armed&&guest_vblanks==7200u&&v32_stop_vblank==12000u&&
               runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"){
                psp::v360::begin_depth=psp::v360::pump_depth;
                psp::v360::enabled=true;
                write_boot_report("v360-ge-owner-profile-active","Original 7200..12000 owner GE command sample");
            }
            if(psp::v360::armed&&guest_vblanks==12000u){
                psp::v360::end_depth=psp::v360::pump_depth;
                psp::v360::enabled=false;
            }
#endif
#ifdef PSP_V293_QA_LOG
            psp::v293::frame=guest_vblanks;
#endif
#ifdef PSP_V288_CLOCK_PROFILE
            if(combat288&&guest_vblanks==begin288){
                auto& p=ben10::v288::profile;p={};p.clock=[]()noexcept->std::uint64_t{return svcGetSystemTick();};p.active=true;
                write_boot_report("v288-clock-profile-active",begin288==7200u?"Original 7200..12000 sampled hook phases and exact boundary calls":"Original 6720..7200, sampled hook phases and exact boundary calls");
            }
            if(combat288&&guest_vblanks==finish288)ben10::v288::profile.active=false;
#endif
#ifdef PSP_V289_DISPLAY_PROFILE
            if(combat289&&guest_vblanks==begin289){
                auto& p=ben10::v289::profile;p={};p.clock=[]()noexcept->std::uint64_t{return svcGetSystemTick();};p.active=true;
                write_boot_report("v289-display-profile-active",begin289==7200u?"Original 7200..12000 direct display and nested callback phases":"Original 6720..7200 direct display and nested callback phases");
            }
            if(combat289&&guest_vblanks==finish289)ben10::v289::profile.active=false;
#endif
#ifdef PSP_V270_HLE_PROFILE
            if(combat270 && guest_vblanks==begin270){
                auto& p=psprecomp::runtime_profile();
                p.enabled=false;p.imports.clear();p.hle_calls=p.hle_ns=0;
                p.clock=[]() noexcept -> std::uint64_t {return svcGetSystemTick();};
                p.ns_per_unit=1e9/268111856.0;p.per_import=true;
                start270=callback_begin;active270=true;p.enabled=true;
                write_boot_report("v270-hle-profile-active",long341?"Original extended route 7200..12000, inclusive HLE timing":"Original matched combat only, inclusive HLE timing");
            }
            if(active270 && guest_vblanks==finish270){
                end270=callback_begin;active270=false;complete270=true;psprecomp::runtime_profile().enabled=false;
            }
#endif
#ifdef PSP_V263_EXCLUSIVE_PROFILE
            if(combat263&&guest_vblanks==begin263){
                psp::v263::active=&psp::v263::owner_profile;
#if defined(PSP_GE_V24) && defined(PSP_GE_V34)
                if(long350){ben10::v24::hot_pc.enabled=true;psprecomp::g_v34_aot_profile=true;}
#endif
                write_boot_report("v263-profile-active",long350?"Original native long 7200..12000":"Original native combat 6720..7200");
            }
            if(combat263&&guest_vblanks==end263){
                psp::v263::active=nullptr;
#if defined(PSP_GE_V24) && defined(PSP_GE_V34)
                if(long350)psprecomp::g_v34_aot_profile=false;
#endif
            }
#endif
#if defined(PSP_GE_V24) && defined(PSP_GE_V34) && defined(PSP_GE_V41)
            if(combat_profile244 && guest_vblanks==6720u){
                ben10::v24::hot_pc.enabled=true;
                psprecomp::g_v34_aot_profile=true;
                psp::v41::profile.enabled=true;
                write_boot_report("v244-combat-profile-active","Original matched combat dispatch samples only");
            }
#endif
#endif
#ifdef PSP_V88_GE_WINDOW
            psp::v88::probe.close(psp::v41::now(),psp::v88::Boundary::Vblank);
            psp::v88::probe.vblank=guest_vblanks;
#ifdef PSP_V95_GE_HAZARD
            psp::v95::set_sampling(guest_vblanks>=6720&&guest_vblanks<7200);
#endif
#endif
#ifdef PSP_V112_NULL_FINISH_CENSUS
            psp::v112::in_combat=guest_vblanks>=6720&&guest_vblanks<7200;
#endif
#ifdef PSP_V171_VM_CENSUS
            psp::v171::profile.set_combat(guest_vblanks>=6720&&guest_vblanks<7200);
#endif
#ifdef PSP_V97_CHAIN_PROFILE
            psp::v97::profile.combat=guest_vblanks>=6720&&guest_vblanks<7200;
#endif
#ifdef PSP_V289_DISPLAY_PROFILE
            ben10::v289::Scope fence289(ben10::v289::CallbackFence);
#endif
            // Fence the GE worker before touching guest framebuffer memory.
            kernel.ge().renderer().sync();
            kernel.ge().renderer().drain();
#ifdef PSP_V117_SNAPSHOT_REPLAY
            if(snapshot117){
#ifdef PSP_V270_HLE_PROFILE
                snapshot117->set_combat(long341?(guest_vblanks>=7200u&&guest_vblanks<12000u):(guest_vblanks>=6720u&&guest_vblanks<7200u));
#else
                snapshot117->set_combat(guest_vblanks>=6720&&guest_vblanks<7200);
#endif
                // Full-session mode never enables expensive synchronous
                // snapshots if this console cannot start the worker.
                snapshot117->set_enabled(snapshot_full_requested?snapshot_full_active:
                    (guest_vblanks>=4320&&guest_vblanks<7200));
            }
#endif
#ifdef PSP_GENERIC_ISO_LAUNCHER
            const auto ge_end=svcGetSystemTick();
            perf_ge_ticks+=ge_end-callback_begin;
#endif
#ifdef PSP_V289_DISPLAY_PROFILE
            fence289.finish();
            ben10::v289::Scope present289(ben10::v289::CallbackPresent);
#endif
            const auto presentation=present_guest(info);
#if defined(PSP_GE_V30) && defined(PSP_V788_HUD_TRACE)
            // Renderer has been synchronized and drained at this callback.
            // Each bounded trace is closed by its own present counter.
            if(hud788_trace && gpu30 && hud788_index<hud788_frames.size() &&
              guest_vblanks>=hud788_frames[hud788_index]){
                char path788[128];
                std::snprintf(path788,sizeof(path788),PSP_REPORT_ROOT "/hud-%llu.trace",
                    static_cast<unsigned long long>(hud788_frames[hud788_index]));
                if(auto*f=std::fopen(path788,"w"))gpu30->set_trace(f,4u);
                ++hud788_index;
            }
#endif

#ifdef PSP_GE_V30
            // Already on the same owner that presents. The existing renderer
            // readback waits for completion and invalidates the transfer buffer.
            // Diagnostic only: extra GPU transfer is excluded from FPS ranking.
            if(framehash501 && gpu30 && guest_vblanks>=next_hash501 &&
               next_hash501<=12000u && presentation==ben10::PspPresentationResult::gpu){
                std::vector<std::uint8_t> rgb501;
                if(gpu30->read_top_screen(rgb501)&&rgb501.size()==400u*240u*3u){
                    const auto hash501=ben10::sha256_hex(rgb501);
                    const auto row501="target="+std::to_string(next_hash501)+
                        " vblank="+std::to_string(guest_vblanks)+" gpu_frames="+
                        std::to_string(presenter.gpu_frames)+" sha256="+hash501;
                    write_boot_report("v501-frame-hash",row501.c_str());
                    ++hashes501;
                }else {++hash_failures501;write_boot_report("v501-frame-hash-failed","Readback unavailable");}
                next_hash501+=240u;
            }
#endif
#ifdef PSP_V289_DISPLAY_PROFILE
            present289.finish();
            ben10::v289::Scope input289(ben10::v289::CallbackInput);
#endif
#ifdef PSP_GENERIC_ISO_LAUNCHER
            perf_present_ticks+=svcGetSystemTick()-ge_end;
#ifdef PSP_GE_V46
            const auto count46=presenter.gpu_frames+presenter.scanout_frames;
            if(count46!=last_present_count) {
                const auto tick=svcGetSystemTick();
                if(last_flip) {
                    const std::uint64_t us=(tick-last_flip)*1000000ull/268111856ull;
                    max_flip_us=std::max(max_flip_us,us);
                    if(measure492)budget492.record(us);
#ifdef PSP_V64_PARALLEL_PACK
                    flip64.record(us);
#endif
                    ++total_flips;if(us>50000u)++slow_flips;
                }
                last_flip=tick;last_present_count=count46;
            }
#endif
#ifdef PSP_GE_V28
            if(progress28.enabled) {
#ifdef PSP_V293_QA_LOG
                psp::v293::Scope progress293(psp::v293::Progress);
#endif
                const auto draws=kernel.ge().renderer().stats().prims;
#ifdef PSP_ISO_CACHE
                const auto reads=iso?iso->cache_stats().disk_reads:0;
#else
                const std::uint64_t reads=0;
#endif
                if(progress28.note(guest_vblanks,presenter.gpu_frames+presenter.scanout_frames,draws,reads)) {
                    char report[384];
                    std::snprintf(report,sizeof(report),"vblanks=%llu unchanged=%llu pc=%08lX ra=%08lX display=%08lX draws=%llu disk_reads=%llu instructions=%llu",
                        (unsigned long long)guest_vblanks,(unsigned long long)progress28.unchanged,
                        (unsigned long)runtime.cpu().pc,(unsigned long)runtime.cpu().gpr[31],
                        (unsigned long)info.topaddr,(unsigned long long)draws,(unsigned long long)reads,
                        (unsigned long long)interpreter.executed());
                    write_boot_report("v28-no-progress",report);
                    if(stall524&&progress28.unchanged>=600)psp::v524::snapshot(kernel.threads(),runtime.cpu(),guest_vblanks,[](const char* tag,const char* text){write_boot_report(tag,text);});
                }
            }
#endif
#endif
            const std::uint64_t now_ms=osGetTime();
            if(now_ms>=previous_vblank_ms) ge_context.performance.record_frame_interval(static_cast<double>(now_ms-previous_vblank_ms));
            previous_vblank_ms=now_ms;
            if(!direct_gpu) poe_ge_c3d_set_performance_mode(&renderer,ge_context.performance.performance_mode()?1:0);
            input->poll(guest_vblanks);
            // Generic PSP system utility: show a neutral host-side slot picker
            // on the bottom console, and do not pass its navigation to the guest.
            auto &savedata = kernel.savedata();
            const auto *dialog = savedata.pending_dialog();
            u32 down = hidKeysDown();
            if(input->pressed & p3p3ds::input::button::Cross) down |= KEY_A;
            if(input->pressed & p3p3ds::input::button::Circle) down |= KEY_B;
            if(input->pressed & p3p3ds::input::button::Up) down |= KEY_DUP;
            if(input->pressed & p3p3ds::input::button::Down) down |= KEY_DDOWN;
            const auto choice = savedata_picker.step(dialog != nullptr,
                dialog ? dialog->slots.size() : 0u,
                dialog && dialog->focus >= 0 ? static_cast<std::size_t>(dialog->focus) : 0u,
                down & KEY_DUP, down & KEY_DDOWN, down & KEY_A, down & KEY_B);
            if (dialog) {
                using namespace p3p3ds::input::button;
                input->pad.buttons &= ~(Up | Down | Cross | Circle);
                if (choice.redraw) {
                    consoleClear();
                    const char *label = dialog->kind == p3p3ds::hle::SavedataDialog::Kind::Load ? "Load" :
                        (dialog->kind == p3p3ds::hle::SavedataDialog::Kind::Save ? "Save" : "Delete");
                    std::printf("PSP storage - %s\n\n", label);
                    const auto first = (savedata_picker.focus / 12u) * 12u;
                    for (std::size_t k = first; k < dialog->slots.size() && k < first + 12u; ++k)
                        std::printf("%c Slot %u [%s]\n", k == savedata_picker.focus ? '>' : ' ',
                            static_cast<unsigned>(k + 1), dialog->slots[k].exists ? "used" : "empty");
                    std::printf("\nD-pad: choose  A: OK  B: Cancel\n");
                }
                if (choice.choice) savedata.resolve(*choice.choice);
            } else if (choice.redraw) {
                consoleClear();
                std::printf("PSP runtime active\n");
            }
#if POE_GE_DIAGNOSTIC_ORIENTATION
            if (hidKeysDown() & KEY_R) {
                poe_ge_c3d_set_tilt_mode(&renderer, renderer.tilt_mode + 1);
                std::printf("tilt_mode=%d\\n", renderer.tilt_mode);
            }
#endif
#ifdef PSP_V293_QA_LOG
            bool app_ok293;
            {psp::v293::Scope app293(psp::v293::AppLoop);app_ok293=aptMainLoop();}
            if(!app_ok293){
#else
            if (!aptMainLoop()) {
#endif
                runtime.stop("Application closed by HOME menu.");
                throw psprecomp::FrontierHalt{};
            }
            if ((hidKeysHeld() & (KEY_START | KEY_SELECT)) == (KEY_START | KEY_SELECT)) {
                runtime.stop("Quit by START+SELECT.");
                throw psprecomp::FrontierHalt{};
            }
#ifdef PSP_GENERIC_ISO_LAUNCHER
            // Do not add an entire hardware refresh wait to an already late
            // guest interval. Keep pacing for fast intervals and preserve
            // the existing double-buffered presentation path.
#ifdef PSP_V289_DISPLAY_PROFILE
            input289.finish();
            ben10::v289::Scope pace289(ben10::v289::CallbackPace);
#endif
            const auto wait_begin=svcGetSystemTick();
#ifndef PSP_V72_NATIVE_PACING
            bool requires_refresh=presentation!=ben10::PspPresentationResult::gpu;
#if defined(PSP_GE_V43) && defined(PSP_V42_FAST)
            // A preserved frame has no new scanout buffer; waiting while
            // already late only delays guest logic. CPU scanout still waits.
            if(presentation==ben10::PspPresentationResult::preserved) requires_refresh=false;
#endif
#endif
#ifdef PSP_GE_V48
            const bool early=pacer48.early(wait_begin,host_vblank_ticks);
#else
            const bool early=wait_begin-perf_last_callback_end < host_vblank_ticks;
#endif
#ifdef PSP_V72_NATIVE_PACING
            const bool wait_required=psp::v48::native_wait(presentation==ben10::PspPresentationResult::gpu,
                presentation==ben10::PspPresentationResult::preserved,early,legacy_pacing);
#else
            const bool wait_required=legacy_pacing || requires_refresh || early;
#endif
            if (wait_required) {
                gspWaitForVBlank();
                perf_wait_ticks+=svcGetSystemTick()-wait_begin;
            } else {
                ++perf_wait_skipped;
            }
#ifdef PSP_V289_DISPLAY_PROFILE
            pace289.finish();
            ben10::v289::Scope report289(ben10::v289::CallbackReport);
#endif
            ++perf_samples;
            const auto report_now=osGetTime();
            if (guest_vblanks == 1u || guest_vblanks % 120u == 0u ||
                report_now-perf_last_ms >= 3000u) {
                const auto decoded_video=ben10::media_v15::video_frames.load(std::memory_order_relaxed);
                auto detail = "vblanks=" + std::to_string(guest_vblanks) +
                    " video_frames_total="+std::to_string(decoded_video)+
                    " video_frames_interval="+std::to_string(decoded_video-perf_last_video_frames)+
                    " gpu_frames=" + std::to_string(presenter.gpu_frames) +
                    " scanout_frames=" + std::to_string(presenter.scanout_frames) +
                    " instructions=" + std::to_string(interpreter.executed()) +
                    " ge_worker_active=" + std::to_string(g_ge_worker_started ? 1 : 0) +
                    " ge_worker_actual_core=" + std::to_string(checked_core(g_ge_worker_core_raw.load())) +
                    " ge_worker_core_raw=" + std::to_string(g_ge_worker_core_raw.load()) +
                    " ge_worker_ideal_core=" + std::to_string(g_ge_worker_ideal.load());
                const auto perf_now=osGetTime();
                perf_last_video_frames=decoded_video;
                const auto presented=presenter.gpu_frames+presenter.scanout_frames;
                if(perf_now>perf_last_ms){
                    const auto elapsed=perf_now-perf_last_ms;
                    detail += " interval_ms=" + std::to_string(elapsed) +
                        " guest_fps_x100=" + std::to_string((guest_vblanks-perf_last_vblank)*100000u/elapsed) +
                        " presented_fps_x100=" + std::to_string((presented-perf_last_presented)*100000u/elapsed);
                }
                const auto us_per_sample=[&](std::uint64_t ticks) {
                    return perf_samples ? static_cast<std::uint64_t>(
                        static_cast<double>(ticks)*1000000.0/268111856.0/perf_samples) : 0ull;
                };
                detail += " samples=" + std::to_string(perf_samples) +
                    " avg_between_callbacks_us=" + std::to_string(us_per_sample(perf_guest_ticks)) +
                    " avg_ge_fence_us=" + std::to_string(us_per_sample(perf_ge_ticks)) +
                    " avg_present_us=" + std::to_string(us_per_sample(perf_present_ticks)) +
                    " avg_host_vblank_wait_us=" + std::to_string(us_per_sample(perf_wait_ticks)) +
                    " host_vblank_wait_skipped=" + std::to_string(perf_wait_skipped) +
                    " interpreter_entries=" + std::to_string(interpreter.entries()) +
                    " preserved_frames=" + std::to_string(presenter.preserved_frames) +
                    " gpu_begin_failures=" + std::to_string(presenter.begin_failures) +
                    " gpu_empty_frames=" + std::to_string(presenter.empty_gpu_frames) +
                    " wad_budget_kib="+std::to_string(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"?runtime.memory().load32(0x089B1A60u):0u)+
                    " guest_sysmem_free="+std::to_string(kernel.sysmem().total_free_memory())+
                    " guest_sysmem_largest="+std::to_string(kernel.sysmem().max_free_memory())+
                    " guest_sysmem_allocs="+std::to_string(kernel.sysmem().allocation_attempts())+
                    " guest_sysmem_frees="+std::to_string(kernel.sysmem().frees())+
                    " guest_sysmem_failures="+std::to_string(kernel.sysmem().allocation_failures())+
                    " guest_stack_failures="+std::to_string(kernel.threads().stack_allocation_failures())+
                    " audio_worker_active=" + std::to_string(audio_output.worker_active()?1:0) +
                    " guest_stdout_calls=" + std::to_string(guest_log.calls) +
                    " guest_stdout_suppressed=" + std::to_string(guest_log.suppressed);
#ifdef PSP_V474_WAD_PROBE
                {const auto& s=psp::v474::wad;
                detail+=" wad_pool_size="+std::to_string(s.size)+" wad_pool_free="+std::to_string(s.last_free)+
                    " wad_pool_min="+std::to_string(s.min_free)+" wad_creations="+std::to_string(s.creations)+
                    " wad_requests="+std::to_string(s.requests)+" wad_oom="+std::to_string(s.fails);}
#endif
#ifdef PSP_GE_V22
                const auto &ge_stats=kernel.ge().renderer().stats();
                const auto ge_timing=ben10::ge_v5_stats();
                detail += " raster_prims="+std::to_string(ge_stats.prims)+
                    " raster_pixels="+std::to_string(ge_stats.pixels)+
                    " raster_shadow_us="+std::to_string(ge_timing.shadow_us)+
                    " native_prepare_us="+std::to_string(ge_timing.native_us)+
                    " duplicate_scanouts="+std::to_string(presenter.duplicate_scanouts)+
                    " texel_cache_hits="+std::to_string(ge_stats.v22_texel_hits)+
                    " texel_cache_misses="+std::to_string(ge_stats.v22_texel_misses);
#ifdef PSP_GE_V23
                detail += " sprite_rows_reused="+std::to_string(ge_stats.v23_sprite_rows_reused)+
                    " sprite_shades_avoided="+std::to_string(ge_stats.v23_sprite_shades_avoided);
#endif
#endif
#ifdef PSP_V26_TEXTURE_CACHE
                const auto &t=ben10::v26::textures.stats;
                detail+=" v26_texture_draws="+std::to_string(t.draws)+" v26_texture_hits="+std::to_string(t.hits)+
                    " v26_texture_decoded="+std::to_string(t.decoded)+" v26_texture_reused="+std::to_string(t.reused_draws);
#endif
                perf_last_ms=perf_now;perf_last_vblank=guest_vblanks;perf_last_presented=presented;
#ifdef PSP_GE_V46
                if(measure492)detail+=" v492_owner_callback_us="+std::to_string(us_per_sample(perf_guest_ticks+perf_ge_ticks+perf_present_ticks))+
                    " v492_intentional_wait_callback_us="+std::to_string(us_per_sample(perf_wait_ticks));
#endif
                perf_guest_ticks=perf_ge_ticks=perf_present_ticks=perf_wait_ticks=0;
                perf_wait_skipped=perf_samples=0;
                const auto heap = mallinfo();
                detail += " heap_capacity=" + std::to_string(__ctru_heap_size) +
                    " heap_used=" + std::to_string(heap.uordblks) +
                    " heap_free=" + std::to_string(heap.fordblks) +
                    " linear_free=" + std::to_string(linearSpaceFree()) +
                    " audio_ready=" + std::to_string(audio_ready?1:0) +
                    " audio_slot_frames="+std::to_string(audio_output.frames_per_buffer())+
                    " audio_max_input_frames="+std::to_string(audio_output.max_input_frames())+
                    " audio_enqueue=" + std::to_string(audio_output.enqueue_calls()) +
                    " audio_pcm_frames=" + std::to_string(audio_output.submitted_frames()) +
                    " audio_dropped_frames=" + std::to_string(audio_output.dropped_frames()) +
                    " audio_channel_restarts=" + std::to_string(audio_output.audio_restarts()) +
                    " audio_cache_flush_failures=" + std::to_string(audio_output.cache_flush_failures());
#ifdef PSP_ISO_CACHE
                if(iso) {
                const auto cache = iso->cache_stats();
                detail += " iso_cache_hits=" + std::to_string(cache.hits) +
                    " iso_cache_misses=" + std::to_string(cache.misses) +
                    " iso_disk_reads=" + std::to_string(cache.disk_reads) +
                    " iso_disk_bytes=" + std::to_string(cache.disk_bytes) +
                    " iso_requested_bytes=" + std::to_string(cache.requested_bytes) +
                    " iso_cache_allocated=" + std::to_string(cache.allocated_bytes) +
                    " iso_bypass_reads=" + std::to_string(cache.bypass_reads);
#ifdef PSP_GE_V26
                detail += " iso_v26_large_hits="+std::to_string(cache.v26_large_hits)+
                    " iso_v26_large_bytes="+std::to_string(cache.v26_large_bytes);
#endif
                }
#endif
#ifdef PSP_GE_V25
                const auto &save=ben10::v25::saves;
                detail += " save_init="+std::to_string(save.init)+" save_polls="+std::to_string(save.polls)+
                    " save_updates="+std::to_string(save.updates)+" save_waiting="+std::to_string(save.waiting)+
                    " save_completed="+std::to_string(save.completed)+" save_mode="+std::to_string(save.mode)+
                    " save_update_us="+std::to_string(save.update_us)+" save_write_us="+std::to_string(save.write_us);
#endif
#ifdef PSP_GE_V32
                if(gpu30){
                    const auto &n=gpu30->native_texture_stats();
                    const auto &g=gpu30->gpu_stats();
                    detail+=" v32_native_hits="+std::to_string(n.hits)+
                        " v32_native_misses="+std::to_string(n.misses)+
                        " v32_native_bad_reads="+std::to_string(n.bad_reads)+
                        " v32_native_capture_count="+std::to_string(n.captured)+
                        " v32_native_read_ticks="+std::to_string(gpu30->native_texture_read_ticks())+
                        " v32_gpu_draws="+std::to_string(g.draws)+
                        " v32_gpu_model_draws="+std::to_string(g.model_draws)+
                        " v32_gpu_fast_draws="+std::to_string(g.fast_draws)+
                        " v32_gpu_upload_ticks="+std::to_string(g.upload_ticks)+
                        " v32_gpu_vertex_ticks="+std::to_string(g.vertex_ticks)+
                        " v32_gpu_wait_ticks="+std::to_string(g.wait_ticks);
#ifdef PSP_GE_V33
                    detail+=" v33_disk_reads="+std::to_string(n.disk_reads)+
                        " v33_disk_bytes="+std::to_string(n.disk_bytes)+
                        " v33_resident_hits="+std::to_string(n.resident_hits)+
                        " v33_resident_bytes="+std::to_string(n.resident_bytes)+
                        " v33_bypassed="+std::to_string(n.bypassed)+
                        " v33_gpu_evictions="+std::to_string(g.texture_evictions)+
                        " v33_gpu_forced_evictions="+std::to_string(g.texture_forced_evictions)+
                        " v33_gpu_recoveries="+std::to_string(g.texture_recoveries);
#endif
                }
#endif
#ifdef PSP_GE_V46
                const auto ge_now=psp::v41::profile.ge_ns;
                detail+=" ge_pump_interval_us="+std::to_string((ge_now-last_ge_ns)/1000u)+
                    " flip_intervals="+std::to_string(total_flips)+" flips_over_50ms="+std::to_string(slow_flips)+
                    " max_flip_us="+std::to_string(max_flip_us);
                #ifdef PSP_V64_PARALLEL_PACK
                detail+=" flip_hist_samples="+std::to_string(flip64.count)+
                    " flip_p50_upper_ms="+std::to_string(flip64.percentile_upper_ms(50))+
                    " flip_p95_upper_ms="+std::to_string(flip64.percentile_upper_ms(95))+
                    " flip_overflow_250ms="+std::to_string(flip64.overflow())+
                    " v64_jobs_total="+std::to_string(psp::v64::worker.jobs)+
                    " v64_wait_ticks_total="+std::to_string(psp::v64::worker.wait_ticks);
                detail+=" flip_hist_bins=";
                bool first_bin=true;
                for(unsigned i=0;i<flip64.bins.size();++i) if(flip64.bins[i]) {
                    if(!first_bin)detail+=",";
                    detail+=std::to_string(i)+":"+std::to_string(flip64.bins[i]);first_bin=false;
                }
                flip64.reset();
#endif
                if(measure492){
                    detail+=" v492_flip_count="+std::to_string(budget492.count)+
                        " v492_le25ms="+std::to_string(budget492.through(1))+
                        " v492_le33333us="+std::to_string(budget492.through(2))+
                        " v492_le34ms="+std::to_string(budget492.through(3))+
                        " v492_le50ms="+std::to_string(budget492.through(5))+
                        " v492_p50_us_upper="+std::to_string(budget492.percentile(50))+
                        " v492_p95_us_upper="+std::to_string(budget492.percentile(95))+
                        " v492_over250ms="+std::to_string(budget492.bins.back());
                    budget492.reset();
                }
                last_ge_ns=ge_now;total_flips=slow_flips=max_flip_us=0;
#endif
                record_perf_report(std::move(detail));

            }
#ifdef PSP_GE_V32
            if(v32_stop_vblank && guest_vblanks>=v32_stop_vblank){
                runtime.stop("V32 diagnostic guest-frame limit reached.");
                throw psprecomp::FrontierHalt{};
            }
#endif
            // Exclude periodic SD report writes from the next guest-work sample.
            perf_last_callback_end=svcGetSystemTick();
#else
            gspWaitForVBlank();
#endif
        };

        std::printf("ISO: %s\n", iso_path.c_str());
        std::printf("BOOT.BIN SHA-256: %s\n", runtime_boot_sha256.c_str());
#if defined(PSP_GENERIC_ISO_LAUNCHER) && !defined(PSP_GENERIC_AOT)
        std::printf("Interpreter mode (no generated guest code)\n");
#else
        std::printf("AOT functions: %lu\n", static_cast<unsigned long>(runtime.function_count()));
#endif
        std::printf("PSP entry: 0x%08lX  GP: 0x%08lX\n",
            static_cast<unsigned long>(entry), static_cast<unsigned long>(module_gp));
        std::printf("Imports: %lu\n", static_cast<unsigned long>(kernel.modules().host_imports().size()));
        std::printf("Renderer: GE HLE -> PICA200 (top screen)\n");
        std::printf("START+SELECT exits.\n\n");
#if defined(PSP_GENERIC_ISO_LAUNCHER) && !defined(PSP_GENERIC_AOT)
        write_boot_report("runtime-starting", "Entering original ELF through Allegrex interpreter.", &ge_context);
#else
        write_boot_report("runtime-starting", "AOT/HLE/GE initialized; entering PSP guest execution.", &ge_context);
#endif
#ifdef PSP_GE_V24
        if(!combat_profile244)if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/hot-pc-profile.flag","rb")) {
            std::fclose(flag);ben10::v24::hot_pc.enabled=true;
#ifdef PSP_GE_V34
            psprecomp::g_v34_aot_profile=true;
#endif
        }
#ifdef PSP_V24_AUDIT
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v24-audit.flag","rb")) {
            std::fclose(flag);runtime.memory().v24_audit_enabled=true;
        }
#endif
#endif
#ifdef PSP_GE_V41
        if(!combat_profile244)if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/hot-pc-time-profile.flag","rb")) {
            std::fclose(flag);psp::v41::profile.enabled=true;
        }
#endif
        const std::uint64_t runtime_started_ticks = svcGetSystemTick();
#ifdef PSP_GENERIC_ISO_LAUNCHER
        perf_last_callback_end=runtime_started_ticks;
        perf_last_ms=osGetTime();
#endif
        try { runtime.run(entry, ~0ull); }
        catch (const psprecomp::FrontierHalt &) {}
        const std::uint64_t runtime_elapsed_ticks = svcGetSystemTick() - runtime_started_ticks;
#ifdef PSP_V293_QA_LOG
        input->close_trace293();psp::v293::report_log.close();
        if(psp::v293::profile){
            const char* const names[]={"input_poll","input_trace","progress","app_loop","report_write"};
            std::string result="input_buffered="+std::to_string(psp::v293::buffer_input)+" report_buffered="+std::to_string(psp::v293::buffer_report)+" failures="+std::to_string(psp::v293::failures)+" input_rows="+std::to_string(psp::v293::input_rows)+" report_rows="+std::to_string(psp::v293::report_rows);
            for(unsigned i=0;i<psp::v293::Count;++i)result+=" "+std::string(names[i])+"_calls="+std::to_string(psp::v293::calls[i])+" "+names[i]+"_ticks="+std::to_string(psp::v293::ticks[i]);
            write_boot_report("v293-qa-log-summary",result.c_str());
        }
#endif
#ifdef PSP_GENERIC_ISO_LAUNCHER
        flush_perf_reports();
#ifdef PSP_GE_V41
#ifdef PSP_GE_V46
#ifdef PSP_GE_V53
#ifdef PSP_GE_V54
#ifdef PSP_GE_V55
        write_boot_report("v59-palettes",("hits="+std::to_string(psp::v59::palettes.hits)+" misses="+std::to_string(psp::v59::palettes.misses)).c_str());
        write_boot_report("v55-audio-empty",("lt20="+std::to_string(audio_output.empty55[0].load())+
            " from20to50="+std::to_string(audio_output.empty55[1].load())+
            " from50to250="+std::to_string(audio_output.empty55[2].load())+
            " over250="+std::to_string(audio_output.empty55[3].load())).c_str());
#endif
        write_boot_report("v54",("mixed_addresses="+std::to_string(psp::v41::mixed_addresses)).c_str());
#endif
        write_boot_report("v53",("addresses="+std::to_string(psp::v53::addresses)+" sequential="+std::to_string(psp::v53::draws)).c_str());
#endif
        write_boot_report("v46-ge",("matrix_words="+std::to_string(psp::v41::matrix_words)+
            " advance_hits="+std::to_string(psp::v41::layout_hits)+" advance_misses="+std::to_string(psp::v41::layout_misses)).c_str());
#endif
        #ifdef PSP_V64_PARALLEL_PACK
        {
            auto& q=psp::v67::queue;
            write_boot_report("v67-queue-summary",("actual_core="+std::to_string(q.actual())+
               " jobs="+std::to_string(q.submitted)+" vertices="+std::to_string(q.vertices)+
               " snapshot_bytes="+std::to_string(q.snapshot_bytes)+" copied_bytes="+std::to_string(q.copied_bytes)+
               " full="+std::to_string(q.queue_full)+" drains="+std::to_string(q.drains)+
               " wait_ticks="+std::to_string(q.wait_ticks)).c_str());
            auto& w=psp::v64::worker;
            write_boot_report("v64-core2-summary",("actual_core="+std::to_string(w.actual())+
                " jobs="+std::to_string(w.jobs)+" vertices="+std::to_string(w.vertices)+
                " serial="+std::to_string(w.serial)+" worker_ticks="+std::to_string(w.worker_ticks)+
                " owner_ticks="+std::to_string(w.owner_ticks)+" wait_ticks="+std::to_string(w.wait_ticks)+
                " copied_bytes="+std::to_string(w.copied_bytes)+" threshold="+std::to_string(w.threshold())).c_str());
        }
#endif
#ifdef PSP_V86_COPY_LOOP
        const auto& copy86=psp::v86::copy_stats;
        write_boot_report("v86-aot-copy",("hits="+std::to_string(copy86.hits)+
            " bytes="+std::to_string(copy86.bytes)+" fallbacks="+std::to_string(copy86.fallbacks)).c_str());
#endif
#ifdef PSP_V88_GE_WINDOW
        psp::v88::probe.close(psp::v41::now(),psp::v88::Boundary::Exit);
        auto report88=[](const char* stage,const psp::v88::Totals& t) {
            std::string s="lists="+std::to_string(t.lists)+" whole="+std::to_string(t.whole)+
                " stalled_or_queued="+std::to_string(t.stalled)+" partial="+std::to_string(t.partial)+
                " callbacks="+std::to_string(t.callbacks)+" transfers="+std::to_string(t.transfers)+" signals="+std::to_string(t.signals)+
                " windows="+std::to_string(t.windows)+" ge_ns="+std::to_string(t.ge_ns)+
                " callback_ns="+std::to_string(t.callback_ns)+" gap_ns="+std::to_string(t.gap_ns)+
                " possible_ns="+std::to_string(t.possible_ns)+" no_callback_transfer_ns="+std::to_string(t.no_callback_transfer_ns)+
                " nested="+std::to_string(t.nested);
            for(unsigned i=0;i<t.boundaries.size();++i)s+=" boundary"+std::to_string(i)+"="+std::to_string(t.boundaries[i])+" call"+std::to_string(i)+"="+std::to_string(t.calls[i]);
            write_boot_report(stage,s.c_str());
        };
        report88("v88-ge-window-all",psp::v88::probe.all);
        report88("v88-ge-window-combat",psp::v88::probe.combat);
#ifdef PSP_V95_GE_HAZARD
        const auto& h95=psp::v95::owner_census.totals;
        const auto s95="windows="+std::to_string(h95.windows)+" page_reads="+std::to_string(h95.pages)
            +" write_requests="+std::to_string(h95.writes)+" windows_overlap="+std::to_string(h95.overlap)
            +" windows_exposed="+std::to_string(h95.exposed)+" windows_unknown="+std::to_string(h95.unknown)
            +" windows_internal="+std::to_string(h95.internal)+" first_conflict_write_sum="+std::to_string(h95.first_conflict_writes)
            +" callback_read_pages="+std::to_string(h95.callback_read_pages)+" callback_write_pages="+std::to_string(h95.callback_write_pages)
            +" callback_ge_overlap_windows="+std::to_string(h95.callback_ge_overlap)
            +" callback_read_after_windows="+std::to_string(h95.callback_read_after)
            +" callback_write_after_windows="+std::to_string(h95.callback_write_after);
        write_boot_report("v95-owner-page-census",s95.c_str());
#endif
#endif
#ifdef PSP_V171_VM_CENSUS
        psp::v171::profile.set_combat(false);
        if(psp::v171::profile.enabled)if(FILE* f171=std::fopen(PSP_REPORT_ROOT "/v171-vm-profile.txt","wb")){
            psp::v171::profile.write(f171,BEN10_EXPECTED_BOOT_SHA256);std::fclose(f171);
            write_boot_report("v171-vm-summary",("calls="+std::to_string(psp::v171::profile.calls)+
                " invalid="+std::to_string(psp::v171::profile.invalid)+" adjacent="+std::to_string(psp::v171::profile.adjacent)+
                " dropped="+std::to_string(psp::v171::profile.pair_dropped)).c_str());
        }
#endif
#ifdef PSP_V97_CHAIN_PROFILE
        psp::v97::profile.combat=false;
        if(FILE *f=std::fopen(PSP_REPORT_ROOT "/v97-chain-profile.txt","wb")){
            psp::v97::profile.write(f,BEN10_EXPECTED_BOOT_SHA256);
            std::fclose(f);
            write_boot_report("v97-chain-profile","Inclusive samples of direct, dynamic, outer and all isolated AOT entries; diagnostic only");
        }
#endif
#ifdef PSP_V101_INDEX_CACHE
        const auto& i101=psp::v101::cache;
        const auto s101="hits="+std::to_string(i101.hits)+" misses="+std::to_string(i101.misses)+" bypasses="+std::to_string(i101.bypasses)+" bytes_reused="+std::to_string(i101.bytes_reused)+" probation="+std::to_string(i101.probation);
        write_boot_report("v101-sequential-index",s101.c_str());
#endif
#ifdef PSP_V103_DIRECT_TRIANGLES
        const auto& t103=psp::v103::stats;
        const auto s103="deferred_draws="+std::to_string(t103.deferred_draws)+" direct_batches="+std::to_string(t103.direct_batches)+" direct_indices="+std::to_string(t103.direct_indices)+" materialized="+std::to_string(t103.materialized);
        write_boot_report("v103-direct-triangle-batches",s103.c_str());
#endif
#ifdef PSP_V112_NULL_FINISH_CENSUS
        const auto& n112=psp::v112::combat.counts;
        const auto& a112=psp::v112::total.counts;
        const auto d112="combat_unknown="+std::to_string(n112[0])+" combat_null="+std::to_string(n112[1])+" combat_nonnull="+std::to_string(n112[2])
            +" all_unknown="+std::to_string(a112[0])+" all_null="+std::to_string(a112[1])+" all_nonnull="+std::to_string(a112[2]);
        write_boot_report("v112-null-finish-census",d112.c_str());
        for(const auto& t123:psp::v112::targets)if(t123.calls){
            char d123[144];
            std::snprintf(d123,sizeof(d123),"pc=%08lx calls=%llu combat=%llu return_only=%u",static_cast<unsigned long>(t123.pc),static_cast<unsigned long long>(t123.calls),static_cast<unsigned long long>(t123.combat),t123.only_return?1u:0u);
            write_boot_report("v123-finish-indirect-target",d123);
        }
        write_boot_report("v123-target-overflow",std::to_string(psp::v112::target_overflow).c_str());
#endif
#ifdef PSP_V117_SNAPSHOT_REPLAY
        if(snapshot117){
            snapshot117->drain(); // final in-flight work belongs in diagnostics
            const auto& m117=snapshot117->metrics;
            const auto d117="snapshot_lists="+std::to_string(m117.snapshot_lists)+" snapshot_draws="+std::to_string(m117.snapshot_draws)
                +" snapshot_bytes="+std::to_string(m117.snapshot_bytes)+" max_snapshot_bytes="+std::to_string(m117.max_snapshot_bytes)
                +" copy_ns="+std::to_string(m117.copy_ns)+" fallback_lists="+std::to_string(m117.fallback_lists)
                +" live_replay_draws="+std::to_string(m117.live_replay_draws)+" stalled_boundaries="+std::to_string(m117.stalled_boundaries)
                +" failed_reads="+std::to_string(m117.failed_reads)
                +" queued_jobs="+std::to_string(m117.queued_jobs)+" completed_jobs="+std::to_string(m117.completed_jobs)
                +" worker_refusals="+std::to_string(m117.worker_refusals)+" work_ns="+std::to_string(m117.work_ns)+" wait_ns="+std::to_string(m117.wait_ns)+" pool_reuses="+std::to_string(m117.pool_reuses);
            write_boot_report("v117-snapshot-replay-summary",d117.c_str());
#ifdef PSP_V256_TEXTURE_TOKENS
            const auto& t256=m117.tokens256;
            if(snapshot117->local_mode370())write_boot_report("v370-local-job-summary",("mode="+std::to_string(snapshot117->local_mode370())+" jobs="+std::to_string(m117.local_jobs370)).c_str());
            if(t256.eligible)write_boot_report("v256-token-owner-summary",("compared="+std::to_string(t256.compared)+" reused="+std::to_string(t256.reused)+" copied="+std::to_string(t256.copied)+" eligible="+std::to_string(t256.eligible)+" reused_ranges="+std::to_string(t256.reused_ranges)+" assigned="+std::to_string(t256.assigned)+" misses="+std::to_string(t256.misses)+" map_failures="+std::to_string(t256.map_failures)+" fast_compared262="+std::to_string(t256.fast_compared262)).c_str());
#endif
                const auto& c212=m117.compare_copy;
                write_boot_report("v212-compare-copy-summary",("compared="+std::to_string(c212.compared)+" reused="+std::to_string(c212.reused)+" copied="+std::to_string(c212.copied)+" ranges="+std::to_string(c212.ranges)+" raw_misses="+std::to_string(c212.raw_misses)+" fast_compared="+std::to_string(c212.fast_compared)+" fast_aligned="+std::to_string(c212.fast_aligned)).c_str());
            if(m117.parallel_seals||m117.parallel_busy||m117.parallel_refused||m117.parallel_failures)
                write_boot_report("v165-parallel-seal-summary",("seals="+std::to_string(m117.parallel_seals)+
                    " bytes="+std::to_string(m117.parallel_bytes)+" owner_ns="+std::to_string(m117.parallel_owner_ns)+
                    " worker_ns="+std::to_string(m117.parallel_worker_ns)+" wait_ns="+std::to_string(m117.parallel_wait_ns)+
                    " busy="+std::to_string(m117.parallel_busy)+" refused="+std::to_string(m117.parallel_refused)+
                    " failures="+std::to_string(m117.parallel_failures)).c_str());
            if(snapshot117->copy_worker339_active())write_boot_report("v339-copy-worker-summary",(
                "seals="+std::to_string(m117.aux339_seals)+" bytes="+std::to_string(m117.aux339_bytes)+
                " gpu_busy="+std::to_string(m117.aux339_gpu_busy)+" actual_raw="+std::to_string(g_copy_raw339.load())+
                " ideal="+std::to_string(g_copy_ideal339.load())+" requested=1 failures="+
                std::to_string(m117.parallel_failures)).c_str());
            if(m117.audio342_seals||m117.audio342_refused)write_boot_report("v342-audio-copy-summary",(
                "seals="+std::to_string(m117.audio342_seals)+" bytes="+std::to_string(m117.audio342_bytes)+
                " helper_bytes="+std::to_string(m117.audio342_helper_bytes)+" gpu_busy="+std::to_string(m117.audio342_gpu_busy)+
                " owner_ns="+std::to_string(m117.audio342_owner_ns)+" worker_ns="+std::to_string(m117.audio342_worker_ns)+
                " wait_ns="+std::to_string(m117.audio342_wait_ns)+" refused="+std::to_string(m117.audio342_refused)+
                " failures="+std::to_string(m117.audio342_failures)).c_str());
            if(m117.compact_lists)write_boot_report("v140-state-tape-summary",
                ("lists="+std::to_string(m117.compact_lists)+" draws="+std::to_string(m117.compact_draws)+
                 " full_bytes="+std::to_string(m117.compact_full_bytes)+" encoded_bytes="+std::to_string(m117.compact_encoded_bytes)).c_str());
#ifdef PSP_V184_SPLIT_STATE
#if defined(PSP_V250_GROUP_TAPE)
            if(m117.split_lists)write_boot_report("v250-group-tape-summary",
#elif defined(PSP_V246_PACKED_TAPE)
            if(m117.split_lists)write_boot_report("v246-packed-tape-summary",
#elif defined(PSP_V224_VERSION_TAPE)
            if(m117.split_lists)write_boot_report("v224-version-tape-summary",
#else
            if(m117.split_lists)write_boot_report("v184-split-state-summary",
#endif
                ("lists="+std::to_string(m117.split_lists)+" draws="+std::to_string(m117.split_draws)+
                 " reuses="+std::to_string(m117.split_reuses)+" compares="+std::to_string(m117.split_compares)+
                 " audits="+std::to_string(m117.split_audits)+" audit_failures="+std::to_string(m117.split_audit_failures)+
                 " full_bytes="+std::to_string(m117.split_full_bytes)+" encoded_bytes="+std::to_string(m117.split_encoded_bytes)
#ifdef PSP_V246_PACKED_TAPE
                 +" raw_blocks="+std::to_string(m117.split_raw_blocks)+" tail_copies="+std::to_string(m117.split_tail_copies)
#endif
                 ).c_str());
#endif
            const auto& layout325=snapshot117->layout325();
            write_boot_report("v325-layout-summary",("hits="+std::to_string(layout325.hits)+" misses="+std::to_string(layout325.misses)).c_str());
            write_boot_report("v328-deferred-footprint-summary",("requests="+std::to_string(m117.deferred328_requests)+
                " dedup="+std::to_string(m117.deferred328_dedup)+" finalized="+std::to_string(m117.deferred328_finalized)+
                " spills="+std::to_string(m117.deferred328_spills)+" premerges="+std::to_string(m117.deferred335_merges)).c_str());
            const auto emit135=[&](const auto& d,const char* phase){
                if(!d.draws)return;
                const auto row=std::string("phase=")+phase+" draws="+std::to_string(d.draws)+
                    " sampled="+std::to_string(d.sampled)+" planning_sample_ns="+std::to_string(d.planning_ns)+
                    " record_sample_ns="+std::to_string(d.record_ns)+" lists="+std::to_string(d.lists)+
                    " preseal_ns="+std::to_string(d.preseal_ns)+" seal_ns="+std::to_string(d.seal_ns)+
                    " bytes="+std::to_string(d.bytes)+" ranges="+std::to_string(d.ranges);
                write_boot_report("v135-owner-snapshot-profile",row.c_str());
            };
            emit135(m117.owner,"all");emit135(m117.combat_owner,"combat");
            const auto& cache144=snapshot117->footprint_cache();
            if(cache144.layout_hits||cache144.layout_misses)write_boot_report("v144-footprint-cache-summary",
                ("layout_hits="+std::to_string(cache144.layout_hits)+" layout_misses="+std::to_string(cache144.layout_misses)+
                 " texture_hits="+std::to_string(cache144.texture_hits)+" texture_misses="+std::to_string(cache144.texture_misses)+
                 " range_hits="+std::to_string(cache144.range_hits)+" range_misses="+std::to_string(cache144.range_misses)).c_str());
            const auto& memo136=snapshot117->index_memo();
            const auto& c255=snapshot117->cover255();
            if(c255.queries)write_boot_report("v255-cover-proof-summary",("queries="+std::to_string(c255.queries)+" hits="+std::to_string(c255.hits)+" remembered="+std::to_string(c255.remembered)+" merged="+std::to_string(c255.merged)).c_str());
            if(psp::v115::v254_scans)write_boot_report("v254-index-extrema-summary",("scans="+std::to_string(psp::v115::v254_scans)+" indices="+std::to_string(psp::v115::v254_indices)).c_str());
            if(memo136.hits||memo136.misses)write_boot_report("v136-index-range-summary",
                ("hits="+std::to_string(memo136.hits)+" misses="+std::to_string(memo136.misses)).c_str());
            for(unsigned i=0;i<snapshot117->fence_names.size();++i){
                const auto emit128=[&](const auto& f,const char* phase){
                    if(!f.count)return;
                    const auto row=std::string("phase=")+phase+" reason="+snapshot117->fence_names[i]+
                        " jobs="+std::to_string(f.count)+" already_done="+std::to_string(f.ready)+
                        " gap_ns="+std::to_string(f.gap_ns)+" wait_ns="+std::to_string(f.wait_ns)+" work_ns="+std::to_string(f.work_ns);
                    write_boot_report("v128-render-fence",row.c_str());
                };
                emit128(m117.fences[i],"all");emit128(m117.combat_fences[i],"combat");
            }
            const auto& c115=psp::v115::census;
            std::string d115="draws="+std::to_string(c115.draws)+" accepted="+std::to_string(c115.accepted)+" framebuffer_omissions="+std::to_string(c115.framebuffer_omissions);
            for(unsigned k=1;k<c115.rejected.size();++k)d115+=" reject"+std::to_string(k)+"="+std::to_string(c115.rejected[k]);
            write_boot_report("v115-footprint-summary",d115.c_str());
        }
#endif
#ifdef PSP_V158_DIRECT_LEAF
        write_boot_report("v373-transaction-leaf-summary",("mode="+std::to_string(static_cast<unsigned>(psp::v373::mode))+" hits="+std::to_string(psp::v373::stats.hits)+" audits="+std::to_string(psp::v373::stats.audits)+" mismatch="+std::to_string(psp::v373::stats.mismatch)+" revoked="+std::to_string(psp::v373::revoked)).c_str());
        write_boot_report("v158-direct-leaf-summary",("verified_mask="+std::to_string(psp::v130::enabled)+" difference_calls="+std::to_string(psp::v130::calls[1])).c_str());
#endif
#ifdef PSP_V130_NATIVE_LEAF
        write_boot_report("v130-native-leaf-summary",("verified_mask="+std::to_string(psp::v130::enabled)+" comparator_calls="+std::to_string(psp::v130::calls[0])+" difference_calls="+std::to_string(psp::v130::calls[1])).c_str());
#endif
#ifdef PSP_V137_SCHEDULER_PROOF
        write_boot_report("v137-scheduler-summary",("enabled="+std::to_string(psp::v137::enabled)+" skips="+std::to_string(psp::v137::skips)+" scans="+std::to_string(psp::v137::scans)+" audits="+std::to_string(psp::v137::audits)+" discrepancies="+std::to_string(psp::v137::discrepancies)+" deadline_skips="+std::to_string(psp::v137::deadline_skips)+" alarm_skips="+std::to_string(psp::v137::alarm_skips)).c_str());
#endif
        const auto& v41=psp::v41::profile;
#ifdef PSP_V318_SOURCE
        write_boot_report("v318-count-summary",("ge_commands="+std::to_string(p3p3ds::host_profile().ge_commands)).c_str());
#endif
        const auto v41_report=std::string("plain_commands=")+std::to_string(v41.plain_commands)+
            " clut_bulk="+std::to_string(v41.clut_bulk)+" clut_reuse="+std::to_string(v41.clut_reuse)+" degenerate_candidates="+std::to_string(v41.degenerate)+
            " ge_ns="+std::to_string(v41.ge_ns)+" ge_pumps="+std::to_string(v41.ge_pumps)+
            " dispatch_samples="+std::to_string(v41.seq/256u)+" dropped="+std::to_string(v41.dropped);
        write_boot_report("v41-ge-time-summary",v41_report.c_str());
#ifdef PSP_GE_V149
#ifdef PSP_V265_PLAIN_CACHE
        const auto& c265=psp::v265::cache.stats;
        if(psp::v265::cache.enabled)write_boot_report("v265-plain-cache-summary",("queries="+std::to_string(c265.queries)+" hits="+std::to_string(c265.hits)+" words="+std::to_string(c265.words)+" unique_writes="+std::to_string(c265.unique_writes)+" fills="+std::to_string(c265.fills)+" misses="+std::to_string(c265.misses)+" audits="+std::to_string(c265.audits)+" failures="+std::to_string(c265.failures)+" mixed_refused="+std::to_string(c265.mixed_refused)+" cross_pc_hits273="+std::to_string(c265.cross_pc_hits)+" probation_skips273="+std::to_string(c265.probation_skips)).c_str());
#endif
#ifdef PSP_V359_REGISTERS
        const auto& q359=psp::v359::stats;
        write_boot_report("v359-ge-registers-summary",("mode="+std::to_string(unsigned(psp::v359::mode))+
            " audit_runs="+std::to_string(q359.audit_runs)+" fast_runs="+std::to_string(q359.fast_runs)+
            " plain="+std::to_string(q359.plain)+" unchanged="+std::to_string(q359.unchanged)+
            " mirror_repairs="+std::to_string(q359.mirror_repairs)+" changed="+std::to_string(q359.changed)).c_str());
#endif
#ifdef PSP_V360_GE_PROFILE
        if(psp::v360::armed){
            psp::v360::enabled=false;
            write_boot_report("v360-ge-owner-summary",("outer_pumps="+std::to_string(psp::v360::outer_pumps)+
              " clock_pairs="+std::to_string(psp::v360::clock_pairs)+" clock_ns="+std::to_string(psp::v360::clock_ns)+
              " clock_bad="+std::to_string(psp::v360::clock_bad)+
              " begin_depth="+std::to_string(psp::v360::begin_depth)+" end_depth="+std::to_string(psp::v360::end_depth)).c_str());
            for(unsigned i=0;i<unsigned(psp::v360::Category::Count);++i){
                const auto& v=psp::v360::rows[i];
                write_boot_report("v360-ge-owner-category",(std::string("category=")+psp::v360::names[i]+
                  " samples="+std::to_string(v.samples)+" ns="+std::to_string(v.ns)+" max_ns="+std::to_string(v.max_ns)).c_str());
            }
        }
#endif
#ifdef PSP_V361_CALLBACK_STACK
        const auto& q361=psp::v361::stats;
        write_boot_report("v361-ge-callback-stack-summary",("mode="+std::to_string(unsigned(psp::v361::mode))+
          " eligible="+std::to_string(q361.eligible)+" fallback="+std::to_string(q361.fallback)+
          " audit="+std::to_string(q361.audit)+" mismatch="+std::to_string(q361.mismatch)+
          " fast="+std::to_string(q361.fast)+" saved_bytes="+std::to_string(q361.saved_bytes)+
          " sync_ns="+std::to_string(q361.sync_ns)+" callback_ns="+std::to_string(q361.callback_ns)+
          " finish_samples="+std::to_string(q361.finish_samples)).c_str());
#endif
#ifdef PSP_V362_SNAPSHOT_EPOCH
        const auto& q363=psp::v363::stats;
        write_boot_report("v363-snapshot-slots-summary",("mode="+std::to_string(unsigned(psp::v363::mode))+
          " plans="+std::to_string(q363.plans)+" compact_fallbacks="+std::to_string(q363.compact_fallbacks)+
          " eligible_ranges="+std::to_string(q363.eligible_ranges)+" eligible_bytes="+std::to_string(q363.eligible_bytes)+
          " untracked="+std::to_string(q363.untracked)+" hits="+std::to_string(q363.hits)+" hit_bytes="+std::to_string(q363.hit_bytes)+
          " audits="+std::to_string(q363.audits)+" audit_bytes="+std::to_string(q363.audit_bytes)+
          " mismatch="+std::to_string(q363.mismatch)+" copied_bytes="+std::to_string(q363.copied_bytes)+
          " fast_skipped_bytes="+std::to_string(q363.fast_skipped_bytes)+" max_storage="+std::to_string(q363.max_storage)+
          " revoked="+std::to_string(psp::v363::revoked)).c_str());
        const auto& q362=psp::v362::stats;
        write_boot_report("v362-snapshot-epoch-summary",("mode="+std::to_string(unsigned(psp::v362::mode))+
          " plans="+std::to_string(q362.plans)+" eligible_ranges="+std::to_string(q362.eligible_ranges)+
          " eligible_bytes="+std::to_string(q362.eligible_bytes)+" untracked_ranges="+std::to_string(q362.untracked_ranges)+
          " token_miss="+std::to_string(q362.token_miss)+" location_miss="+std::to_string(q362.location_miss)+
          " hits="+std::to_string(q362.hits)+" hit_bytes="+std::to_string(q362.hit_bytes)+
          " audits="+std::to_string(q362.audits)+" audit_bytes="+std::to_string(q362.audit_bytes)+
          " mismatch="+std::to_string(q362.mismatch)+" copied_bytes="+std::to_string(q362.copied_bytes)+
          " fast_skipped_bytes="+std::to_string(q362.fast_skipped_bytes)+" revoked="+std::to_string(psp::v362::revoked)).c_str());
#endif
        if(psp::v371::mode!=psp::v371::Mode::Off){
            const auto& u=psp::v371::stats;
            write_boot_report("v371-unroll-copy-summary",("mode="+std::to_string(static_cast<unsigned>(psp::v371::mode))+" ranges="+std::to_string(u.ranges)+" unrolled_bytes="+std::to_string(u.unrolled_bytes)+" bulk_bytes="+std::to_string(u.bulk_bytes)+" audits="+std::to_string(u.audits)+" audit_bytes="+std::to_string(u.audit_bytes)+" mismatch="+std::to_string(u.mismatch)+" revoked="+std::to_string(psp::v371::revoked)).c_str());
        }
        const auto& q367=psp::v367::stats;
        write_boot_report("v367-snapshot-vfp-summary",("mode="+std::to_string(unsigned(psp::v367::mode))+
          " plans="+std::to_string(q367.plans)+" ranges="+std::to_string(q367.ranges)+
          " burst_ranges="+std::to_string(q367.burst_ranges)+" burst_bytes="+std::to_string(q367.burst_bytes)+
          " exact_bytes="+std::to_string(q367.exact_bytes)+" fallback_bytes="+std::to_string(q367.fallback_bytes)+
          " audits="+std::to_string(q367.audits)+" audit_bytes="+std::to_string(q367.audit_bytes)+
          " mismatch="+std::to_string(q367.mismatch)+" revoked="+std::to_string(psp::v367::revoked)).c_str());
        const auto& q365=psp::v365::stats;
        write_boot_report("v365-snapshot-burst-summary",("mode="+std::to_string(unsigned(psp::v365::mode))+
          " plans="+std::to_string(q365.plans)+" ranges="+std::to_string(q365.ranges)+
          " burst_ranges="+std::to_string(q365.burst_ranges)+" burst_bytes="+std::to_string(q365.burst_bytes)+
          " exact_bytes="+std::to_string(q365.exact_bytes)+" fallback_bytes="+std::to_string(q365.fallback_bytes)+
          " audits="+std::to_string(q365.audits)+" audit_bytes="+std::to_string(q365.audit_bytes)+
          " mismatch="+std::to_string(q365.mismatch)+" revoked="+std::to_string(psp::v365::revoked)).c_str());
        const auto& m149=psp::v149::stats;
        write_boot_report("v149-ge-mixed-summary",("enabled="+std::to_string(psp::v149::enabled)+
            " runs="+std::to_string(m149.runs)+" words="+std::to_string(m149.words)+
            " address_first="+std::to_string(m149.address_first)+" extended="+std::to_string(m149.extended)+
            " full="+std::to_string(m149.full)).c_str());
#endif
        if(v41.enabled)if(FILE *f=std::fopen(PSP_REPORT_ROOT "/hot-pc-time-profile.txt","wb")) {
            v41.write(f,runtime_boot_sha256.c_str());std::fclose(f);
        }
#endif
#ifdef PSP_V263_EXCLUSIVE_PROFILE
        psp::v263::active=nullptr;
        if(combat263)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v263-native-exclusive.txt","wb")){
            psp::v263::owner_profile.write(f,runtime_boot_sha256.c_str());std::fclose(f);
        }
#endif
#ifdef PSP_V270_HLE_PROFILE
        psprecomp::runtime_profile().enabled=false;
        if(complete270 && end270>start270)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v270-hle-inclusive.txt","wb")){
            const auto& p=psprecomp::runtime_profile();
            std::fprintf(f,"PSP_HLE_V270\nboot_sha256=%s\nwall_ticks=%llu hle_ticks=%llu hle_calls=%llu\n",runtime_boot_sha256.c_str(),(unsigned long long)(end270-start270),(unsigned long long)p.hle_ns,(unsigned long long)p.hle_calls);
            for(const auto& kv:p.imports){const auto& e=kv.second;
                std::fprintf(f,"%s %08lx %llu %llu\n",e.library.c_str(),(unsigned long)e.nid,(unsigned long long)e.calls,(unsigned long long)e.ns);
            }
            std::fclose(f);
        }
#endif
#ifdef PSP_V289_DISPLAY_PROFILE
        ben10::v289::profile.active=false;
        if(combat289){
            static const char* const names[]={"direct_wait","advance_display","collect_interrupts","dispatch","block_current","callback_fence","callback_present","callback_input","callback_pace","callback_report"};
            const auto& p=ben10::v289::profile;std::string report;
            for(unsigned i=0;i<ben10::v289::Count;++i){report+=std::string(names[i])+"_calls="+std::to_string(p.calls[i])+" "+names[i]+"_ticks="+std::to_string(p.ticks[i])+" ";}
            report+="nonempty_interrupts="+std::to_string(p.nonempty_interrupts)+" interrupt_count="+std::to_string(p.interrupt_count);
            write_boot_report("v289-display-profile-summary",report.c_str());
        }
#endif
#ifdef PSP_V288_CLOCK_PROFILE
        ben10::v288::profile.active=false;
        if(combat288){
            const auto& p=ben10::v288::profile;
            write_boot_report("v288-clock-profile-summary",("calls="+std::to_string(p.calls)+" samples="+std::to_string(p.samples)+" lock_samples="+std::to_string(p.lock_samples)+" scheduler_samples="+std::to_string(p.scheduler_samples)+" sample_ticks="+std::to_string(p.sample_ticks)+" lock_ticks="+std::to_string(p.lock_ticks)+" scheduler_ticks="+std::to_string(p.scheduler_ticks)+" boundary_calls="+std::to_string(p.boundary_calls)+" boundary_ticks="+std::to_string(p.boundary_ticks)+" interrupt_deliveries="+std::to_string(p.interrupt_deliveries)).c_str());
        }
#endif
#ifdef PSP_V292_PGO_GEN
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"&&guest_vblanks==7200u&&v32_stop_vblank==7200u){
            const auto p=psp::v292::export_all(PSP_REPORT_ROOT "/v292-pgo");
            write_boot_report("v292-pgo-export",("files="+std::to_string(p.files)+" failed="+std::to_string(p.failed)+" bytes="+std::to_string(p.bytes)).c_str());
        }
#endif
#ifdef PSP_V292_PGO_USE
        write_boot_report("v292-pgo-use","Exact original unit49 profile feedback; no training instrumentation");
#endif
#ifdef PSP_V291_PRIM_FAST
        if(psp::v291::enabled)write_boot_report("v291-prim-fast-summary",("fast_prims="+std::to_string(psp::v291::fast_prims)).c_str());
#endif
#ifdef PSP_V395_OWNER_TIME
        if(owner395){
            auto& t=psp::v395::owner;t.end_window();
            write_boot_report("v395-owner-summary",("begin="+std::to_string(t.begin)+" finish="+std::to_string(t.finish)+" total="+std::to_string(t.total())+" bad="+std::to_string(t.bad_clock)+" pairs="+std::to_string(t.pairs)+" clock_ticks="+std::to_string(t.clock_overhead_ticks)).c_str());
            for(unsigned i=0;i<unsigned(psp::v395::Category::Count);++i)write_boot_report("v395-owner-category",(std::string("category=")+psp::v395::names[i]+" ticks="+std::to_string(t.ticks[i])+" entries="+std::to_string(t.entries[i])).c_str());
        }
#endif
#ifdef PSP_V396_NATIVE_FULL
        psp::v396::stop();
        if(full396)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v396-native-full.txt","wb")){
            psp::v396::owner.write(f,runtime_boot_sha256.c_str());std::fclose(f);
        }
#endif
#ifdef PSP_V398_BLOCK_PROFILE
        psp::v398::stop();
        if(block398)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v398-block-profile.txt","wb")){
            psp::v398::owner.write(f,runtime_boot_sha256.c_str());std::fclose(f);
        }
#endif
#ifdef PSP_V400_VFPU_COPY
        write_boot_report("v400-vfpu-copy-summary",("quad="+std::to_string(psp::v399::enabled)+" copy="+std::to_string(psp::v400::enabled)).c_str());
#endif
#ifdef PSP_V402_DIRECT_MATRIX
        write_boot_report("v402-matrix-summary",("quad="+std::to_string(psp::v399::enabled)+" copy="+std::to_string(psp::v400::enabled)+" matrix="+std::to_string(psp::v402::enabled)).c_str());
#endif
#ifdef PSP_V403_FORWARD
        write_boot_report("v403-forward-summary",("quad="+std::to_string(psp::v399::enabled)+" copy="+std::to_string(psp::v400::enabled)+" matrix="+std::to_string(psp::v402::enabled)+" wide="+std::to_string(psp::v403::enabled)).c_str());
#endif
#ifdef PSP_V405_PGO_GEN
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"&&guest_vblanks==12000u&&v32_stop_vblank==12000u){
            const auto p=psp::v405::export_all(PSP_REPORT_ROOT "/v405-pgo");
            write_boot_report("v405-pgo-export",("files="+std::to_string(p.files)+" failed="+std::to_string(p.failed)+" bytes="+std::to_string(p.bytes)).c_str());
        }
#endif
#ifdef PSP_V405_PGO_USE
        write_boot_report("v405-pgo-use","Exact unit31 profile feedback; no training instrumentation");
#endif
#ifdef PSP_V408_COMBINED
        write_boot_report("v408-combined-summary",("quad="+std::to_string(psp::v399::enabled)+" copy="+std::to_string(psp::v400::enabled)+" wide="+std::to_string(psp::v403::enabled)+" leaf="+std::to_string(unsigned(psp::v397::mode))+" returns="+std::to_string(psp::v401::enabled)).c_str());
        if(psp::v397::mode==psp::v397::Mode::Count){for(unsigned i=0;i<psp::v397::counters.size();++i){const auto& c=psp::v397::counters[i];if(c.attempted)write_boot_report("v408-leaf-count",("unit="+std::to_string(i)+" attempted="+std::to_string(c.attempted)+" accepted="+std::to_string(c.accepted)+" guard="+std::to_string(c.guard_refused)+" range="+std::to_string(c.range_refused)).c_str());}}
#endif
#ifdef PSP_V411_PAIR_STACK
        write_boot_report("v411-pair-stack-summary",("quad="+std::to_string(psp::v399::enabled)+" copy="+std::to_string(psp::v400::enabled)+" wide="+std::to_string(psp::v403::enabled)+" stack="+std::to_string(psp::v411::stack)).c_str());
#endif
#ifdef PSP_V406_MATRIX_AUDIT
        write_boot_report("v406-matrix-audit-summary",psp::v406::enabled?"enabled=1":"enabled=0");
        for(unsigned i=0;i<psp::v406::cache.counts.size();++i){const auto& c=psp::v406::cache.counts[i];write_boot_report("v406-matrix-site",("site="+std::to_string(i)+" calls="+std::to_string(c.calls)+" hits="+std::to_string(c.hits)+" misses="+std::to_string(c.miss)+" mismatch="+std::to_string(c.mismatch)).c_str());}
        auto report_capacity=[&](unsigned capacity,const auto& cache){for(unsigned i=0;i<cache.counts.size();++i){const auto& c=cache.counts[i];write_boot_report("v406-matrix-capacity-site",("capacity="+std::to_string(capacity)+" site="+std::to_string(i)+" calls="+std::to_string(c.calls)+" hits="+std::to_string(c.hits)+" misses="+std::to_string(c.miss)+" mismatch="+std::to_string(c.mismatch)).c_str());}};
        report_capacity(64,psp::v406::cache64);report_capacity(256,psp::v406::cache256);
#endif
#ifdef PSP_V413_MATRIX_CACHE
        {const auto& c=psp::v413::cache.counts;write_boot_report("v413-matrix-cache",("mode="+std::to_string(psp::v413::mode)+" calls="+std::to_string(c.calls)+" hits="+std::to_string(c.hits)+" last_hits="+std::to_string(c.last_hits)+" misses="+std::to_string(c.misses)+" refused="+std::to_string(c.refused)+" changed="+std::to_string(c.changed)).c_str());}
#endif
#ifdef PSP_V415_COMBINED
        write_boot_report("v415-combined-summary",("quad="+std::to_string(psp::v399::enabled)+" copy="+std::to_string(psp::v400::enabled)+" wide="+std::to_string(psp::v403::enabled)+" leaf="+std::to_string(unsigned(psp::v397::mode))+" returns="+std::to_string(psp::v401::enabled)+" return49="+std::to_string(psp::v415::enabled)).c_str());
        if(psp::v397::mode==psp::v397::Mode::Count){for(unsigned i=0;i<psp::v397::counters.size();++i){const auto& c=psp::v397::counters[i];if(c.attempted)write_boot_report("v415-leaf-count",("unit="+std::to_string(i)+" attempted="+std::to_string(c.attempted)+" accepted="+std::to_string(c.accepted)+" guard="+std::to_string(c.guard_refused)+" range="+std::to_string(c.range_refused)).c_str());}}
#endif
#ifdef PSP_V416_COMBINED
        write_boot_report("v416-combined-summary",("quad="+std::to_string(psp::v399::enabled)+" copy="+std::to_string(psp::v400::enabled)+" wide="+std::to_string(psp::v403::enabled)+" leaf="+std::to_string(unsigned(psp::v397::mode))+" returns="+std::to_string(psp::v401::enabled)+" clone49="+std::to_string(psp::v416::enabled)).c_str());
        if(psp::v397::mode==psp::v397::Mode::Count){for(unsigned i=0;i<psp::v397::counters.size();++i){const auto& c=psp::v397::counters[i];if(c.attempted)write_boot_report("v416-leaf-count",("unit="+std::to_string(i)+" attempted="+std::to_string(c.attempted)+" accepted="+std::to_string(c.accepted)+" guard="+std::to_string(c.guard_refused)+" range="+std::to_string(c.range_refused)).c_str());}}
#endif
#ifdef PSP_V418_GENERIC_MEMORY
        write_boot_report("v418-hle-memory",psp::v418::enabled?"enabled=1":"enabled=0");
#endif
#ifdef PSP_V419_SAS_STABLE
        {const auto& c=psp::v419::stats;write_boot_report("v419-sas-stable-summary",("mode="+std::to_string(unsigned(psp::v419::mode))+" voices="+std::to_string(c.voices)+" total_samples="+std::to_string(c.total_samples)+" eligible="+std::to_string(c.eligible)+" samples="+std::to_string(c.samples)+" vag="+std::to_string(c.vag)+" pcm="+std::to_string(c.pcm)+" equal_volume="+std::to_string(c.equal_volume)+" audits="+std::to_string(c.audits)+" failures="+std::to_string(c.failures)+" fast="+std::to_string(c.fast)+" pitch_ok="+std::to_string(c.pitch_ok)+" envelope_ok="+std::to_string(c.envelope_ok)+" source_ok="+std::to_string(c.source_ok)+" revoked="+std::to_string(psp::v419::revoked)).c_str());}
#endif
#ifdef PSP_V420_VAG_CACHE
        {const auto& c=psp::v420::stats;write_boot_report("v420-vag-cache-summary",("mode="+std::to_string(unsigned(psp::v420::mode))+" calls="+std::to_string(c.calls)+" eligible="+std::to_string(c.eligible)+" hits="+std::to_string(c.hits)+" misses="+std::to_string(c.misses)+" audits="+std::to_string(c.audits)+" failures="+std::to_string(c.failures)+" fast="+std::to_string(c.fast)+" revoked="+std::to_string(psp::v420::revoked)).c_str());}
#endif
#ifdef PSP_V421_SAS_PITCH
        {const auto& c=psp::v421::stats;write_boot_report("v421-sas-pitch-summary",("mode="+std::to_string(unsigned(psp::v421::mode))+" voices="+std::to_string(c.voices)+" total_samples="+std::to_string(c.total_samples)+" eligible="+std::to_string(c.eligible)+" samples="+std::to_string(c.samples)+" vag="+std::to_string(c.vag)+" pcm="+std::to_string(c.pcm)+" equal_volume="+std::to_string(c.equal_volume)+" audits="+std::to_string(c.audits)+" failures="+std::to_string(c.failures)+" fast="+std::to_string(c.fast)+" pitch_ok="+std::to_string(c.pitch_ok)+" below_unity="+std::to_string(c.below_unity)+" unity="+std::to_string(c.unity)+" above_unity="+std::to_string(c.above_unity)+" stable="+std::to_string(c.stable)+" stable_samples="+std::to_string(c.stable_samples)+" source_ok="+std::to_string(c.source_ok)+" revoked="+std::to_string(psp::v421::revoked)).c_str());}
#endif
#ifdef PSP_V423_VAG_BLOCK
        {const auto& c=psp::v423::stats;write_boot_report("v423-vag-block-summary",("enabled="+std::to_string(psp::v423::enabled)+" voices="+std::to_string(c.voices)+" samples="+std::to_string(c.samples)+" direct="+std::to_string(c.direct_samples)+" boundaries="+std::to_string(c.boundary_samples)).c_str());}
#endif
#ifdef PSP_V424_VAG_LEVEL
        {const auto& c=psp::v424::stats;write_boot_report("v424-vag-level-summary",("enabled="+std::to_string(psp::v424::enabled)+" voices="+std::to_string(c.voices)+" samples="+std::to_string(c.samples)+" recalculations="+std::to_string(c.recalculations)).c_str());}
#endif
#ifdef PSP_V422_SAS_OUTPUT
        {const auto& c=psp::v422::stats;write_boot_report("v422-sas-output-summary",("mode="+std::to_string(unsigned(psp::v422::mode))+" calls="+std::to_string(c.calls)+" eligible="+std::to_string(c.eligible)+" samples="+std::to_string(c.samples)+" scratch="+std::to_string(c.scratch)+" refused="+std::to_string(c.refused)+" audits="+std::to_string(c.audits)+" failures="+std::to_string(c.failures)+" fast="+std::to_string(c.fast)+" revoked="+std::to_string(psp::v422::revoked)).c_str());}
#endif
#ifdef PSP_V425_VAG_DSP
        write_boot_report("v425-vag-dsp-summary",("enabled="+std::to_string(psp::v425::enabled)+" blocks="+std::to_string(psp::v425::blocks)).c_str());
#endif
#ifdef PSP_V428_SNAPSHOT_LOOKUP
        write_boot_report("v428-snapshot-lookup-summary",("mode="+std::to_string(unsigned(psp::v428::mode))+" hits="+std::to_string(psp::v428::hits.load())+" misses="+std::to_string(psp::v428::misses.load())+" failures="+std::to_string(psp::v428::failures.load())).c_str());
#endif
#ifdef PSP_V429_SNAPSHOT_ADD
        {const auto& c=psp::v429::stats;write_boot_report("v429-snapshot-add-summary",("mode="+std::to_string(unsigned(psp::v429::mode))+" hits="+std::to_string(c.hits)+" misses="+std::to_string(c.misses)+" failures="+std::to_string(c.failures)).c_str());}
#endif
#ifdef PSP_V431_BLOCK_PROFILE
        psp::v431::stop();
        if(block431)for(unsigned i=0;i<psp::v431::targets.size();++i){
            const auto name=std::string(PSP_REPORT_ROOT)+"/v431-block-"+std::to_string(i)+".txt";
            if(FILE* f=std::fopen(name.c_str(),"wb")){psp::v431::owner[i].write(f,runtime_boot_sha256.c_str());std::fclose(f);}
        }
#endif
#ifdef PSP_V432_UNIT24_SPAN
        write_boot_report("v432-unit24-span-summary",("enabled="+std::to_string(psp::v432::enabled)).c_str());
#endif
#ifdef PSP_V433_UNIT24_COMBINED
        write_boot_report("v433-unit24-span-summary",("enabled="+std::to_string(psp::v433::enabled)).c_str());
#endif
#ifdef PSP_V434_BLOCK_PROFILE
        psp::v434::stop();
        if(block431)for(unsigned i=0;i<psp::v434::specs.size();++i){
            const auto name=std::string(PSP_REPORT_ROOT)+"/v434-block-"+std::to_string(i)+".txt";
            if(FILE* f=std::fopen(name.c_str(),"wb")){psp::v434::owner[i].write(f,runtime_boot_sha256.c_str());std::fclose(f);}
        }
#endif
#ifdef PSP_V436_UNIT0_LOOP
        write_boot_report("v436-unit0-loop-summary",("enabled="+std::to_string(psp::v436::enabled)).c_str());
#endif
#ifdef PSP_V437_HOT_SPAN
        write_boot_report("v437-hot-span-summary",("enabled="+std::to_string(psp::v437::enabled)).c_str());
#endif
#ifdef PSP_V435_BLOCK_PROFILE
        psp::v435::stop();
        if(block435)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v435-block-profile.txt","wb")){
            psp::v435::owner.write(f,runtime_boot_sha256.c_str());std::fclose(f);
        }
#endif
#ifdef PSP_V438_VM_DISPATCH
        write_boot_report("v438-vm-dispatch-summary",("enabled="+std::to_string(psp::v438::enabled)).c_str());
#endif
#ifdef PSP_V439_VM_CENSUS
        psp::v439::active=false;
        if(census439)if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v439-vm-census.txt","wb")){psp::v439::write(f,runtime_boot_sha256.c_str());std::fclose(f);}
#endif
#ifdef PSP_V440_VM_DENSE
        write_boot_report("v440-vm-dense-summary",("enabled="+std::to_string(psp::v440::enabled)).c_str());
#endif
#ifdef PSP_V441_PARALLEL_BURST
        {const auto& st=psp::v441::stats;const auto& c=st.copy;write_boot_report("v441-parallel-burst-summary",("mode="+std::to_string(unsigned(psp::v441::mode))+" plans="+std::to_string(st.plans)+" submitted="+std::to_string(st.submitted)+" refused="+std::to_string(st.refused)+" helper_bytes="+std::to_string(st.helper_bytes)+" ranges="+std::to_string(c.ranges)+" bytes="+std::to_string(c.bytes)+" exact="+std::to_string(c.exact)+" bulk="+std::to_string(c.bulk)+" fallback="+std::to_string(c.fallback)+" audits="+std::to_string(c.audits)+" mismatch="+std::to_string(c.mismatch)+" revoked="+std::to_string(psp::v441::revoked)).c_str());}
#endif
#ifdef PSP_V443_BALANCED_BURST
        write_boot_report("v443-parallel-balance-summary",("mode="+std::to_string(unsigned(psp::v443::mode))+" balance="+std::to_string(psp::v443::balance())+" indexed="+std::to_string(psp::v443::indexed())).c_str());
#endif
#ifdef PSP_V444_BLOCK_PROFILE
        psp::v444::stop();
        if(block444)for(unsigned i=0;i<psp::v444::targets.size();++i){
            const auto name=std::string(PSP_REPORT_ROOT)+"/v444-block-"+std::to_string(i)+".txt";
            if(FILE* f=std::fopen(name.c_str(),"wb")){psp::v444::owner[i].write(f,runtime_boot_sha256.c_str());std::fclose(f);}
        }
#endif
#ifdef PSP_V445_GE_PACK
        {const auto& c=psp::v445::stats;write_boot_report("v445-ge-pack-summary",("mode="+std::to_string(unsigned(psp::v445::mode))+" calls="+std::to_string(c.calls)+" accepted="+std::to_string(c.accepted)+" refused="+std::to_string(c.refused)+" words="+std::to_string(c.words)+" audits="+std::to_string(c.audits)+" mismatch="+std::to_string(c.mismatch)+" revoked="+std::to_string(psp::v445::revoked)).c_str());}
#endif
#ifdef PSP_V449_GE_BURST
        {const auto& c=psp::v449::stats;write_boot_report("v449-ge-burst-summary",("mode="+std::to_string(unsigned(psp::v449::mode))+" calls="+std::to_string(c.calls)+" completed="+std::to_string(c.completed)+" words="+std::to_string(c.words)+" audits="+std::to_string(c.audits)+" mismatch="+std::to_string(c.mismatch)+" revoked="+std::to_string(psp::v449::revoked)).c_str());}
#endif
        const auto stats = "instructions=" + std::to_string(interpreter.executed()) +
            " interpreter_entries=" + std::to_string(interpreter.entries());
        write_boot_report("interpreter-summary", stats.c_str(), &ge_context);
        p3p3ds::install_interpreter_fallback(nullptr);
#endif
        {
            const auto& s344=psp::v344::stats;
            write_boot_report("v344-sas-view-summary",("mode="+std::to_string(static_cast<unsigned>(psp::v344::mode))+
                " calls="+std::to_string(s344.calls)+" audits="+std::to_string(s344.audits)+" failures="+std::to_string(s344.failures)+
                " pcm_views="+std::to_string(s344.pcm_views)+" vag_views="+std::to_string(s344.vag_views)+
                " pcm_samples="+std::to_string(s344.pcm_samples)+" vag_blocks="+std::to_string(s344.vag_blocks)+
                " scratch_calls="+std::to_string(s344.scratch_calls)).c_str());
        }
        {
            const auto& g349=psp::v349::totals;
            write_boot_report("v349-group-copy-summary",("mode="+std::to_string(static_cast<unsigned>(psp::v349::mode))+
                " plans="+std::to_string(g349.plans)+" logical_ranges="+std::to_string(g349.logical_ranges)+
                " groups="+std::to_string(g349.groups)+" logical_bytes="+std::to_string(g349.logical_bytes)+
                " gap_bytes="+std::to_string(g349.gap_bytes)+" checks="+std::to_string(g349.checks)+
                " failures="+std::to_string(g349.failures)).c_str());
        }
#ifdef PSP_V356_HOT_DISPATCH
        write_boot_report("v356-hot-dispatch-summary",("mode="+std::to_string(static_cast<unsigned>(psp::v356::mode))+
            " direct30="+std::to_string(psp::v356::direct30)+" direct49="+std::to_string(psp::v356::direct49)+
            " local30="+std::to_string(psp::v356::local30)+" local49="+std::to_string(psp::v356::local49)).c_str());
#endif
        {
            const auto& q=psp::v357::stats;
            write_boot_report("v357-sas-suffix-summary",("mode="+std::to_string(static_cast<unsigned>(psp::v357::mode))+
                " calls="+std::to_string(q.calls)+" eligible="+std::to_string(q.eligible)+" submitted="+std::to_string(q.submitted)+
                " refused="+std::to_string(q.refused)+" completed="+std::to_string(q.completed)+" worker_voices="+std::to_string(q.worker_voices)+
                " worker_samples="+std::to_string(q.worker_samples)+" audits="+std::to_string(q.audits)+
                " failures="+std::to_string(q.failures)+" worker_failures="+std::to_string(q.worker_failures)).c_str());
        }
        psp::v357::hook={};
        write_boot_report("v347-sas-vag-summary",("active="+std::to_string(psp::v347::enabled)+" blocks="+std::to_string(psp::v347::blocks)).c_str());
        audio_output.stop_worker(); // drain queued PCM before reading final worker metrics
        kernel.ge().renderer().sync();
        kernel.ge().renderer().drain();
        present_guest(kernel.display().framebuf(0));
#ifdef PSP_GE_V30
        if(gpu30) {
            const auto &s=gpu30->gpu_stats();
            const auto details=std::string("gpu_presents=")+std::to_string(s.gpu_presents)+
                " cpu_presents="+std::to_string(s.cpu_presents)+" skipped_presents="+std::to_string(s.skipped_presents)+
                " model_draws="+std::to_string(s.model_draws)+" skipped_prims="+std::to_string(s.skipped_prims)+
                " texture_hits="+std::to_string(s.texture_hits)+" texture_uploads="+std::to_string(s.texture_uploads)+
#ifdef PSP_GE_V31
                " texture_recoveries="+std::to_string(s.texture_recoveries)+
                " texture_failures="+std::to_string(s.texture_failures)+
                " color_test_draws="+std::to_string(s.color_test_draws)+
                " alpha_mask_draws="+std::to_string(s.alpha_mask_draws)+
#endif
                " target_textures="+std::to_string(s.target_textures)+
                " hash_ticks="+std::to_string(s.hash_ticks)+
                " upload_ticks="+std::to_string(s.upload_ticks)+
                " wait_ticks="+std::to_string(s.wait_ticks)+
                " prep_ticks="+std::to_string(s.prep_ticks)+
                " vertex_ticks="+std::to_string(s.vertex_ticks)+
                " uniform_ticks="+std::to_string(s.uniform_ticks)+
                " submit_ticks="+std::to_string(s.submit_ticks)+
                " command_flushes="+std::to_string(s.command_flushes)+
                " arena_flushes="+std::to_string(s.arena_flushes)+
                " targets="+std::to_string(s.targets);
            write_boot_report("v30-direct-gpu-summary",details.c_str());
#ifdef PSP_V340_SOURCE
            const auto &s340=gpu30->signature_stats340();
            write_boot_report("v340-signature-summary",("mode="+std::to_string(gpu30->signature_mode340())+
                " eligible="+std::to_string(s340.eligible)+" skipped_words="+std::to_string(s340.skipped_words)+
                " audits="+std::to_string(s340.audits)+" failures="+std::to_string(s340.failures)).c_str());
#endif
#ifdef PSP_V329_SOURCE
            write_boot_report("v329-quiet-gpu-timing",gpu30->quiet329()?"active=1":"active=0");
#endif
#ifdef PSP_V94_QUIET_GPU_TIMING
            write_boot_report("v94-gpu-timing","detail_timers=disabled gpu_counters=enabled frame_pacing=unchanged");
#endif
#ifdef PSP_V76_UNIFORM_GROUPS
            write_boot_report("v76-uniform-groups",("world_hits="+std::to_string(gpu30->v76_world_hits())+
                " world_updates="+std::to_string(gpu30->v76_world_updates())+
                " bone_hits="+std::to_string(gpu30->v76_bone_hits())+
                " bone_updates="+std::to_string(gpu30->v76_bone_updates())).c_str());
#endif
#ifdef PSP_GE_V41
            const auto target_size=gpu30->render_target_size();
            const auto scale_detail=std::string("target_size=")+std::to_string(target_size)+
                " visible_width="+std::to_string(target_size==256?240:480)+
                " visible_height="+std::to_string(target_size==256?136:272)+
                " output_width=400 output_height=240 simple_lighting="+std::to_string(gpu30->simple_lighting()?1:0);
            write_boot_report("v42-render-scale",scale_detail.c_str());
#ifdef PSP_GE_V43
            const auto v43=std::string("temporal=")+std::to_string(gpu30->v43_temporal())+" texture_skips="+std::to_string(gpu30->v43_texture_skips());
            write_boot_report("v43-performance",v43.c_str());
#ifdef PSP_GE_V44
            const auto v44=std::string("fused_vertices=")+std::to_string(gpu30->v44_fused_vertices())+
                " effects="+std::to_string(gpu30->v44_effects())+" effect_draws_skipped="+std::to_string(gpu30->v44_effect_draws());
            write_boot_report("v44-performance",v44.c_str());
#ifdef PSP_V522_INDEX_COMPACT
            const auto ic522=gpu30->compact_stats522();
            const auto row522="mode="+std::to_string(gpu30->compact_mode522())+" physical_budget="+std::to_string(gpu30->physical_budget523())+
                " frames="+std::to_string(ic522.frame_count)+" logical_bytes="+std::to_string(ic522.logical_bytes)+
                " physical_bytes="+std::to_string(ic522.physical_bytes)+" skipped_bytes="+std::to_string(ic522.skipped_bytes)+
                " flush_calls="+std::to_string(ic522.flush_calls)+" array_reservations="+std::to_string(ic522.array_reservations)+
                " capacity_flushes="+std::to_string(ic522.capacity_flushes)+" batch_capacity_flushes="+std::to_string(ic522.batch_capacity_flushes);
            write_boot_report("v522-index-compact",row522.c_str());
#ifdef PSP_V533_STRIP_CENSUS
            const auto c533=gpu30->census_stats533();
            const auto row533="mode="+std::to_string(gpu30->census_mode533())+
                " batches="+std::to_string(c533.batches)+" all_strip_multi="+std::to_string(c533.all_strip_multi)+
                " eligible="+std::to_string(c533.eligible)+" logical_words="+std::to_string(c533.logical_words)+
                " strip_words="+std::to_string(c533.strip_words)+" avoided_words="+std::to_string(c533.avoided_words)+
                " rejected="+std::to_string(c533.rejected)+" single="+std::to_string(c533.single)+" other="+std::to_string(c533.other);
            write_boot_report("v533-strip-census",row533.c_str());
#ifdef PSP_V539_STRIP_BRIDGE
            const auto b539=gpu30->bridge_stats539();
            const auto row539="mode="+std::to_string(gpu30->bridge_mode539())+
                " batches="+std::to_string(b539.batches)+" spans="+std::to_string(b539.spans)+
                " logical_words="+std::to_string(b539.logical_words)+" physical_words="+std::to_string(b539.physical_words)+
                " saved_words="+std::to_string(b539.saved_words)+" saved_bytes="+std::to_string(b539.saved_bytes)+
                " fallbacks="+std::to_string(b539.fallbacks)+" fallback_words="+std::to_string(b539.fallback_words)+
                " failures="+std::to_string(b539.failures);
            write_boot_report("v539-strip-bridge",row539.c_str());
#endif
#endif
#endif
#ifdef PSP_V517_SINGLE_ARRAYS
            const auto as517=gpu30->arrays_stats517();
            const auto row517="mode="+std::to_string(gpu30->arrays_mode517())+
                " arrays="+std::to_string(as517.arrays)+" indices_avoided="+std::to_string(as517.indices_avoided)+
                " vertices="+std::to_string(as517.vertices)+" deferred="+std::to_string(as517.deferred)+
                " materialized="+std::to_string(as517.materialized)+" materialize_failures="+std::to_string(as517.materialize_failures)+" list="+std::to_string(as517.list)+
                " strip="+std::to_string(as517.strip)+" fan="+std::to_string(as517.fan);
            write_boot_report("v517-single-array",row517.c_str());
#endif
#ifdef PSP_V516_INDEX_STM
            const auto row516="mode="+std::to_string(gpu30->indices_mode516())+
                " calls="+std::to_string(gpu30->indices_calls516())+
                " vertices="+std::to_string(gpu30->indices_vertices516())+
                " indices="+std::to_string(gpu30->indices_words516());
            write_boot_report("v516-index-stm",row516.c_str());
#endif
#ifdef PSP_V511_UV_BYTES
            const auto row511="mode="+std::to_string(gpu30->raw_uv_bytes511())+
                " calls="+std::to_string(gpu30->raw_uv_calls511());
            write_boot_report("v511-uv-bytes",row511.c_str());
#endif
#ifdef PSP_V512_EXPANDED_RAW
            const auto row512="requested="+std::to_string(gpu30->raw_expand_requested512())+
                " active="+std::to_string(gpu30->raw_expand_active512())+
                " vertex_bytes="+std::to_string(gpu30->vertex_arena_bytes())+
                " transient_bytes="+std::to_string(gpu30->transient_vertex_arena_bytes())+
                " resident_bank="+std::to_string(gpu30->raw_resident_bank512());
            write_boot_report("v512-expanded-raw",row512.c_str());
#endif
#ifdef PSP_V509_RAW_BURST
            const auto& c509=gpu30->raw_burst_stats509();
            const auto row509="mode="+std::to_string(gpu30->raw_burst_mode509())+
                " calls="+std::to_string(c509.calls)+" bytes="+std::to_string(c509.bytes)+
                " bulk="+std::to_string(c509.bulk)+" audits="+std::to_string(c509.audits)+
                " mismatch="+std::to_string(c509.mismatch)+" revoked="+std::to_string(c509.revoked);
            write_boot_report("v509-raw-copy",row509.c_str());
#endif
#ifdef PSP_V504_RAW_POLICY
            const auto policy504="mode="+std::to_string(gpu30->raw_policy504());
            write_boot_report("v504-raw-policy",policy504.c_str());
            const auto& census504=gpu30->raw_census504();
            constexpr unsigned sigs504[]={483u,39u,20519u,499u};
            for(unsigned q=0;q<4;++q)for(unsigned k=0;k<5;++k){
                const auto& bin=census504.cells[q][k];if(!bin.calls)continue;
                const auto row504="signature="+std::to_string(sigs504[q])+" bucket="+std::to_string(k)+
                    " calls="+std::to_string(bin.calls)+" vertices="+std::to_string(bin.vertices)+
                    " raw_bytes="+std::to_string(bin.raw_bytes)+" canonical_bytes="+std::to_string(bin.canonical_bytes);
                write_boot_report("v504-raw-census",row504.c_str());
            }
#endif
            const auto summary501="enabled="+std::to_string(framehash501)+
                " hashes="+std::to_string(hashes501)+" failures="+std::to_string(hash_failures501);
            write_boot_report("v501-frame-hash-summary",summary501.c_str());
#ifdef PSP_V495_RAW_VERTEX
            const auto& rv495=gpu30->raw_vertex_stats495();
            write_boot_report("v495-raw-vertex",("mode="+std::to_string(gpu30->raw_vertex_mode495())+
                " eligible="+std::to_string(rv495.eligible)+" vertices="+std::to_string(rv495.vertices)+
                " raw_bytes="+std::to_string(rv495.raw_bytes)+" canonical_bytes="+std::to_string(rv495.canonical_bytes)+
                " used="+std::to_string(rv495.used)+" switches="+std::to_string(rv495.switches)+" rejected="+std::to_string(rv495.rejected)+" allocation_failures="+std::to_string(rv495.allocation_failures)).c_str());
#endif
#ifdef PSP_V486_SKIP_CENSUS
            const auto& sk=gpu30->v486_skip_stats();
            write_boot_report("v486-skipped-draws",("unsupported_primitive="+std::to_string(sk[0])+
                " target_missing="+std::to_string(sk[1])+" texture_missing="+std::to_string(sk[2])+
                " index_oversize="+std::to_string(sk[3])+" screen_alloc="+std::to_string(sk[4])+
                " model_oversize="+std::to_string(sk[5])+" run_alloc="+std::to_string(sk[6])+
                " model_alloc="+std::to_string(sk[7])+" max_index_bytes="+std::to_string(sk[8])+
                " max_model_bytes="+std::to_string(sk[9])).c_str());
#endif
            const auto& d484=psp::v44::v484_stats;
            write_boot_report("v484-vertex-direct",("mode="+std::to_string(unsigned(psp::v44::v484_mode))+
                " calls="+std::to_string(d484.calls)+" vertices="+std::to_string(d484.vertices)+
                " audits="+std::to_string(d484.audits)+" mismatch="+std::to_string(d484.mismatch)+
                " float_components="+std::to_string(d484.float_components)+" quantized_components="+std::to_string(d484.quantized_components)+
                " weight_vertices="+std::to_string(d484.weight_vertices)+" revoked="+std::to_string(psp::v44::v484_revoked)+
                " layout_overflow="+std::to_string(psp::v44::v484_bin_overflow)).c_str());
            if(psp::v44::v484_mode==psp::v44::V484Mode::Audit){
                for(const auto& b:psp::v44::v484_bins)if(b.key)
                    write_boot_report("v484-layout",("signature="+std::to_string(b.key-1u)+
                        " calls="+std::to_string(b.calls)+" vertices="+std::to_string(b.vertices)).c_str());
            }
#ifdef PSP_V69_NATIVE_RESOLUTION
            const auto native_profile=std::string("exact_vertex_pack=")+std::to_string(gpu30->exact_vertex_pack())+
                " target_size="+std::to_string(gpu30->render_target_size())+
                " temporal="+std::to_string(gpu30->v43_temporal())+
                " simple_lighting="+std::to_string(gpu30->simple_lighting())+
                " effects_reduced="+std::to_string(gpu30->v44_effects());
            write_boot_report("v69-native-profile",native_profile.c_str());
#endif
#endif
#endif
#endif
#ifdef PSP_GE_V34
            const auto v34=std::string("fast_draws=")+std::to_string(s.fast_draws)+
                " model_batches="+std::to_string(s.model_batches)+
                " model_runs="+std::to_string(s.model_runs)+
                " run_draws="+std::to_string(s.run_draws)+
                " layout_cache_hits="+std::to_string(s.layout_cache_hits)+
                " layout_cache_misses="+std::to_string(s.layout_cache_misses)+
                " vertex_arena_bytes="+std::to_string(gpu30->vertex_arena_bytes())+
                " fill_ticks="+std::to_string(s.fill_ticks);
            write_boot_report("v34-geometry-summary",v34.c_str());
#endif
#ifdef PSP_GE_V35
            const auto geom=gpu30->geometry_resident_stats();
            const auto v35=std::string("hits=")+std::to_string(geom.hits)+
                " misses="+std::to_string(geom.misses)+
                " blocked="+std::to_string(geom.blocked)+
                " bypasses="+std::to_string(geom.bypasses)+
                " bytes_reused="+std::to_string(geom.bytes_reused)+
                " bytes_written="+std::to_string(geom.writes)+
                " transient_vertex_bytes="+std::to_string(gpu30->transient_vertex_arena_bytes());
            write_boot_report("v35-resident-geometry-summary",v35.c_str());
#ifdef PSP_GE_V36
            const auto &id=gpu30->texture_identity_stats();
            const auto v36=std::string("hits=")+std::to_string(id.hits)+
                " hashes="+std::to_string(id.hashes)+" bypasses="+std::to_string(id.bypasses)+
                " compared_span_bytes="+std::to_string(id.bytes_compared)+
                " hash_span_bytes="+std::to_string(id.bytes_hashed)+
                " resident_bytes="+std::to_string(id.resident_bytes)+
                " budget="+std::to_string(id.budget)+" evictions="+std::to_string(id.evictions)+
                " front_hits="+std::to_string(gpu30->texture_front_hits())+
                " unlit_batches="+std::to_string(gpu30->unlit_batches());
            write_boot_report("v36-texture-identity-summary",v36.c_str());
#ifdef PSP_V256_TEXTURE_TOKENS
            if(id.snapshot_checks||id.snapshot_hits)write_boot_report("v256-token-worker-summary",("checks="+std::to_string(id.snapshot_checks)+" checked_bytes="+std::to_string(id.snapshot_checked_bytes)+" hits="+std::to_string(id.snapshot_hits)+" avoided_bytes="+std::to_string(id.snapshot_bytes_avoided)+" failures="+std::to_string(id.snapshot_failures)).c_str());
#endif
#ifdef PSP_GE_V38
            const auto large=gpu30->large_geometry_stats();
            const auto v38=std::string("candidates=")+std::to_string(large.candidates)+
                " hits="+std::to_string(large.hits)+" misses="+std::to_string(large.misses)+
                " blocked="+std::to_string(large.blocked)+" bypasses="+std::to_string(large.bypasses)+
                " too_large="+std::to_string(large.too_large)+" raw_missing="+std::to_string(large.raw_missing)+
                " bytes_reused="+std::to_string(large.bytes_reused)+" bytes_written="+std::to_string(large.bytes_written);
            write_boot_report("v38-medium-geometry-summary",v38.c_str());
#ifdef PSP_V497_RAW_RESIDENT
            write_boot_report("v497-raw-resident",("mode="+std::to_string(gpu30->raw_resident497())+" hits="+std::to_string(large.raw_hits497)+
                " writes="+std::to_string(large.raw_writes497)+" bytes="+std::to_string(large.raw_bytes497)).c_str());
#endif
#ifdef PSP_GE_V55
            write_boot_report("v489-geometry-admit",("mode="+std::to_string(unsigned(psp::v489::mode))+
                 " queries="+std::to_string(large.admission_queries)+" admitted="+std::to_string(large.admission_admitted)+
                 " bypassed="+std::to_string(large.admission_bypassed)+" active_submissions="+std::to_string(large.admission_active_submissions)+
                 " transitions="+std::to_string(large.admission_transitions)).c_str());
#endif
#ifdef PSP_GE_V55
            write_boot_report("v483-geometry-retain",("enabled="+std::to_string(psp::v483::enabled)+
                " overflow_resets="+std::to_string(large.overflow_resets)+" retentions="+std::to_string(large.retentions)+
                " retained_entries="+std::to_string(large.retained_entries)+" retained_bytes="+std::to_string(large.retained_bytes)+
                " moved_bytes="+std::to_string(large.moved_bytes)).c_str());
#endif
#ifdef PSP_V338_SOURCE
            const auto t338=gpu30->texture_equal338(),g338=gpu30->geometry_equal338();
            write_boot_report("v338-worker-equal-summary",("mode="+std::to_string(gpu30->worker_mode338())+
                " texture_calls="+std::to_string(t338.calls)+" texture_bytes="+std::to_string(t338.bytes)+
                " texture_audits="+std::to_string(t338.audits)+" texture_failures="+std::to_string(t338.failures)+
                " geometry_calls="+std::to_string(g338.calls)+" geometry_bytes="+std::to_string(g338.bytes)+
                " geometry_audits="+std::to_string(g338.audits)+" geometry_failures="+std::to_string(g338.failures)).c_str());
#endif
#if defined(PSP_V257_GEOMETRY_TOKENS) && defined(PSP_GE_V55)
            if(large.snapshot_audits||large.snapshot_hits)write_boot_report("v257-token-geometry-summary",("checks="+std::to_string(large.snapshot_audits)+" checked_bytes="+std::to_string(large.snapshot_audited_bytes)+" hits="+std::to_string(large.snapshot_hits)+" avoided_bytes="+std::to_string(large.snapshot_bytes)+" failures="+std::to_string(large.snapshot_failures)).c_str());
#endif
#ifdef PSP_GE_V55
            write_boot_report("v68-geometry-proof",("checks="+std::to_string(large.proof_checks)+
                " hits="+std::to_string(large.proof_hits)+" bytes_avoided="+std::to_string(large.proof_bytes)+
                " audits="+std::to_string(large.proof_audits)+" failures="+std::to_string(large.proof_failures)).c_str());
#endif
#ifdef PSP_GE_V39
            gpu30->finish_geometry_capture();
            const auto &bank39=gpu30->native_geometry_stats();
            const auto &ranges39=gpu30->index_range_stats();
            const auto v39=std::string("geometry_hits=")+std::to_string(bank39.hits)+
                " geometry_misses="+std::to_string(bank39.misses)+" geometry_bytes="+std::to_string(bank39.bytes_reused)+
                " geometry_entries="+std::to_string(bank39.entries)+" resident_bytes="+std::to_string(bank39.resident_bytes)+
                " captured="+std::to_string(bank39.captured)+" capture_bytes="+std::to_string(bank39.capture_bytes)+
                " index_hits="+std::to_string(ranges39.hits)+" index_misses="+std::to_string(ranges39.misses)+
                " index_bypasses="+std::to_string(ranges39.bypasses)+" material_translations="+std::to_string(gpu30->material_translations())+
                " material_reuses="+std::to_string(gpu30->material_reuses());
            write_boot_report("v39-native-pipeline-summary",v39.c_str());
#ifdef PSP_GE_V40
            const auto v40=std::string("epoch_hits=")+std::to_string(id.epoch_hits)+
                " epoch_checks="+std::to_string(id.epoch_checks)+
                " epoch_bytes_avoided="+std::to_string(id.epoch_bytes_avoided)+
                " epoch_audit_failures="+std::to_string(id.epoch_audit_failures)+
                " extra_texture_front_hits="+std::to_string(gpu30->v40_texture_front_hits())+
                " signature_joins="+std::to_string(gpu30->v40_signature_joins())+
                " signature_builds="+std::to_string(gpu30->v40_signature_builds())+
                " dispatch_hits="+std::to_string(runtime.v40_dispatch_hits())+
                " dispatch_misses="+std::to_string(runtime.v40_dispatch_misses());
            write_boot_report("v40-cpu-epoch-summary",v40.c_str());
#ifdef PSP_V384_TEXTURE_PALETTE
            write_boot_report("v384-palette-summary",("enabled="+std::to_string(gpu30->palette384_enabled())+
                " starts="+std::to_string(gpu30->palette384_starts())+" second="+std::to_string(gpu30->palette384_second())+
                " joins="+std::to_string(gpu30->palette384_joins())+" dual_batches="+std::to_string(gpu30->palette384_dual_batches())).c_str());
#ifdef PSP_V389_WORLD_PALETTE
            write_boot_report("v389-world-palette-summary",("enabled="+std::to_string(gpu30->world389_enabled())+
                " starts="+std::to_string(gpu30->world389_starts())+" new_slots="+std::to_string(gpu30->world389_new_slots())+
                " joins="+std::to_string(gpu30->world389_joins())+" multi_batches="+std::to_string(gpu30->world389_multi_batches())).c_str());
#endif
#ifdef PSP_V385_LAZY_PALETTE
            write_boot_report("v385-lazy-summary",("enabled="+std::to_string(gpu30->palette385_enabled())+
                " setups="+std::to_string(gpu30->palette385_setups())+" restores="+std::to_string(gpu30->palette385_restores())+
                " binds1="+std::to_string(gpu30->palette385_bind1())).c_str());
#ifdef PSP_V393_LATE_PALETTE
            write_boot_report("v393-late-summary",("enabled="+std::to_string(gpu30->palette393_enabled())+
                " attempts="+std::to_string(gpu30->palette393_attempts())+" converted="+std::to_string(gpu30->palette393_converted())+
                " vertices="+std::to_string(gpu30->palette393_vertices())+" shape="+std::to_string(gpu30->palette393_shape())+
                " capacity="+std::to_string(gpu30->palette393_capacity())).c_str());
#endif
#ifdef PSP_V387_ALPHA_PALETTE
            write_boot_report("v387-alpha-palette-summary",("enabled="+std::to_string(gpu30->palette387_enabled())+
                " starts="+std::to_string(gpu30->palette387_starts())+" replace="+std::to_string(gpu30->palette387_replace_starts())+
                " opaque="+std::to_string(gpu30->palette387_opaque_starts())+" joins="+std::to_string(gpu30->palette387_joins())+
                " dual_batches="+std::to_string(gpu30->palette387_dual_batches())).c_str());
#ifdef PSP_V391_UNOBSERVED_ALPHA
            write_boot_report("v391-unobserved-alpha-summary",("enabled="+std::to_string(gpu30->palette391_enabled())+
                " starts="+std::to_string(gpu30->palette391_unobserved_starts())).c_str());
#endif
#endif
#endif
#endif
#ifdef PSP_V381_BATCH_CENSUS
            const auto &c381=gpu30->batch_census381();
            write_boot_report("v381-batch-split-summary",("observed="+std::to_string(c381.observed)+
                " joins="+std::to_string(c381.joins)+" no_active="+std::to_string(c381.no_active)+
                " shape_errors="+std::to_string(c381.shape_errors)+" zero_mask="+std::to_string(c381.zero_mask)).c_str());
            for(unsigned mask=0;mask<c381.masks.size();++mask)if(c381.masks[mask])
                write_boot_report("v381-batch-mask",("mask="+std::to_string(mask)+" count="+std::to_string(c381.masks[mask])).c_str());
#ifdef PSP_V382_TEXTURE_CENSUS
            const auto &c382=gpu30->texture_census382();
            const auto t382=std::string("texture_only=")+std::to_string(c382.texture_only)
                +" missing="+std::to_string(c382.missing)
                +" target_or_non_cpu="+std::to_string(c382.target_or_non_cpu)
                +" same_descriptor="+std::to_string(c382.same_descriptor)
                +" same_uv="+std::to_string(c382.same_uv)
                +" unlit_unskinned="+std::to_string(c382.unlit_unskinned)
                +" dual_candidate="+std::to_string(c382.dual_candidate)
                +" alias_pointer="+std::to_string(c382.alias_pointer)
                +" samples="+std::to_string(c382.samples)
                +" sample_equal="+std::to_string(c382.sample_equal)
                +" sample_different="+std::to_string(c382.sample_different)
                +" sample_ineligible="+std::to_string(c382.sample_ineligible)
                +" sample_bytes="+std::to_string(c382.sample_bytes)
                +" pair_upper_bound="+std::to_string(c382.pair_upper_bound)
                +" pair_restart="+std::to_string(c382.pair_restart)
                +" lighting_size_change="+std::to_string(c382.lighting_size_change)
                +" bone_size_change="+std::to_string(c382.bone_size_change)
                +" both_size_change="+std::to_string(c382.both_size_change)
                +" unknown_size="+std::to_string(c382.unknown_size);
            write_boot_report("v382-texture-census",t382.c_str());
#endif
#endif
#endif
#endif
#endif
#endif
#endif
#ifdef PSP_GE_V32
            gpu30->finish_native_capture();
            const auto &n=gpu30->native_texture_stats();
            const auto native_report=std::string("hits=")+std::to_string(n.hits)+
                " misses="+std::to_string(n.misses)+" bad_reads="+std::to_string(n.bad_reads)+
                " bytes="+std::to_string(n.bytes)+" read_ticks="+std::to_string(gpu30->native_texture_read_ticks())+
                " captured="+std::to_string(n.captured)+" capture_bytes="+std::to_string(n.capture_bytes);
            write_boot_report("v32-native-texture-summary",native_report.c_str());
#ifdef PSP_GE_V33
            const auto resident_report=std::string("hits=")+std::to_string(n.resident_hits)+
                " disk_reads="+std::to_string(n.disk_reads)+" disk_bytes="+std::to_string(n.disk_bytes)+
                " served_bytes="+std::to_string(n.bytes)+" resident_entries="+std::to_string(n.resident_entries)+
                " resident_bytes="+std::to_string(n.resident_bytes)+" bypassed="+std::to_string(n.bypassed)+
                " bad_reads="+std::to_string(n.bad_reads)+" preload_bytes="+std::to_string(n.preload_bytes)+
                " preload_ticks="+std::to_string(v33_preload_ticks)+
                " gpu_evictions="+std::to_string(s.texture_evictions)+
                " gpu_forced_evictions="+std::to_string(s.texture_forced_evictions)+
                " gpu_recoveries="+std::to_string(s.texture_recoveries)+
                " gpu_peak_bytes="+std::to_string(s.texture_peak_bytes)+
                " gpu_budget="+std::to_string(gpu30->texture_budget());
            write_boot_report("v33-resident-summary",resident_report.c_str());
#endif
#endif
            runtime.memory().vram_write_observer={};
        }
#endif
#if defined(PSP_GE_V39) && defined(PSP_GENERIC_ISO_LAUNCHER)
        if(loose39) {
            const auto io39=loose39->prefetch_stats();
            const auto io_detail=std::string("active=")+std::to_string(io39.active)+
                " actual_core="+std::to_string(io39.actual_core)+" hits="+std::to_string(io39.hits)+
                " bytes="+std::to_string(io39.bytes)+" requests="+std::to_string(io39.requests)+
                " completed="+std::to_string(io39.completed)+" failed="+std::to_string(io39.failed)+
                " busy="+std::to_string(io39.busy);
            write_boot_report("v39-read-ahead-summary",io_detail.c_str());
        }
#endif
        const std::string display_summary=
            "gpu_frames="+std::to_string(presenter.gpu_frames)+
            " scanout_frames="+std::to_string(presenter.scanout_frames)+
            " preserved_frames="+std::to_string(presenter.preserved_frames)+
            " begin_failures="+std::to_string(presenter.begin_failures)+
            " empty_gpu_frames="+std::to_string(presenter.empty_gpu_frames);
        write_boot_report("display-presenter-summary",display_summary.c_str(),&ge_context);
#ifdef PSP_GE_V22
        const auto &v22_stats=kernel.ge().renderer().stats();
        const auto v22_report=std::string("duplicate_scanouts=")+std::to_string(presenter.duplicate_scanouts)+
            " output_bytes_avoided="+std::to_string(presenter.duplicate_scanout_bytes)+
            " texel_cache_hits="+std::to_string(v22_stats.v22_texel_hits)+
            " texel_cache_misses="+std::to_string(v22_stats.v22_texel_misses);
        write_boot_report("performance-v22-summary",v22_report.c_str(),&ge_context);
#endif
#ifdef PSP_GE_V23
        const auto &v23_stats=kernel.ge().renderer().stats();
        const auto v23_report=std::string("sprite_rows_reused=")+std::to_string(v23_stats.v23_sprite_rows_reused)+
            " sprite_shades_avoided="+std::to_string(v23_stats.v23_sprite_shades_avoided);
        write_boot_report("performance-v23-summary",v23_report.c_str(),&ge_context);
#endif
#ifdef PSP_GE_V24
        std::string v24_report="merged_draws="+std::to_string(ge_context.v24_merged_draws)+
            " hot_pc_dropped="+std::to_string(ben10::v24::hot_pc.dropped);
#ifdef PSP_V24_AUDIT
        const auto &audit=runtime.memory().v24_audit;
        v24_report+=" audit_enabled="+std::to_string(runtime.memory().v24_audit_enabled)+
            " external_mapping_requests="+std::to_string(audit.external_accesses)+
            " external_mapping_bytes="+std::to_string(audit.external_bytes)+
            " ge_mapping_requests="+std::to_string(audit.ge_accesses)+
            " scanout_mapping_requests="+std::to_string(audit.scanout_accesses);
#endif
        write_boot_report("performance-v24-summary",v24_report.c_str(),&ge_context);
        if(ben10::v24::hot_pc.enabled) {
            if(FILE *profile=std::fopen(PSP_REPORT_ROOT "/hot-pc-profile.txt","wb")) {
                ben10::v24::hot_pc.write(profile,runtime_boot_sha256.c_str());std::fclose(profile);
            }
        }
#endif
#ifdef PSP_GE_V25
        const auto &sv=ben10::v25::saves;
        const auto save_summary=std::string("init=")+std::to_string(sv.init)+" polls="+std::to_string(sv.polls)+
            " updates="+std::to_string(sv.updates)+" waiting="+std::to_string(sv.waiting)+
            " completed="+std::to_string(sv.completed)+" update_us="+std::to_string(sv.update_us)+
            " max_update_us="+std::to_string(sv.max_update_us)+" writes="+std::to_string(sv.writes)+
            " write_bytes="+std::to_string(sv.write_bytes)+" write_us="+std::to_string(sv.write_us)+
            " last_mode="+std::to_string(sv.mode)+" last_result="+std::to_string(sv.result);
        write_boot_report("savedata-v25-summary",save_summary.c_str(),&ge_context);
#ifdef PSP_V25_SYNC
        const auto &sync=ge_context.v25_sync;
        const auto sync_summary=std::string("enabled=")+std::to_string(sync.enabled)+
            " target_mismatches="+std::to_string(sync.mismatches)+" mixed_targets="+std::to_string(sync.mixed_targets)+
            " suppressed_native_draws="+std::to_string(sync.suppressed_draws)+" cooldown_frames="+std::to_string(sync.cooldown_frames)+
            " native_target_matches="+std::to_string(sync.native_matches)+" gpu_fences="+std::to_string(presenter.gpu_fences)+
            " gpu_fences_avoided="+std::to_string(presenter.gpu_fences_avoided);
        write_boot_report("performance-v25-summary",sync_summary.c_str(),&ge_context);
#ifdef PSP_GE_V27
        const auto report27=std::string("adaptive=")+std::to_string(sync.adaptive)+
            " retry_probes="+std::to_string(sync.adaptive_probes)+
            " peak_cooldown="+std::to_string(sync.peak_cooldown);
        write_boot_report("performance-v27-summary",report27.c_str(),&ge_context);
#ifdef PSP_GE_V28
        const auto report28=std::string("preflight=")+std::to_string(ge_context.v28_preflight)+
            " rejected_before_texture="+std::to_string(ge_context.v28_preflight_rejects);
        write_boot_report("performance-v28-summary",report28.c_str(),&ge_context);
#ifdef PSP_GE_V29
        for(const auto &pair:sync.pairs) if(pair.count) {
            char msg[256];
            std::snprintf(msg,sizeof(msg),"draw=%08lx/%lu/%lu display=%08lx/%lu/%lu count=%llu",
                (unsigned long)pair.draw.address,(unsigned long)pair.draw.stride,(unsigned long)pair.draw.format,
                (unsigned long)pair.display.address,(unsigned long)pair.display.stride,(unsigned long)pair.display.format,
                (unsigned long long)pair.count);
            write_boot_report("v29-target-pair",msg);
        }
        write_boot_report("v29-target-other",std::to_string(sync.other_pairs).c_str());
#endif
#endif
#endif
#endif
#endif
#ifdef PSP_V26_TEXTURE_CACHE
        const auto &t26=ben10::v26::textures.stats;
        const auto report26=std::string("draws=")+std::to_string(t26.draws)+
            " reused_draws="+std::to_string(t26.reused_draws)+
            " decoded="+std::to_string(t26.decoded)+" hits="+std::to_string(t26.hits)+
            " rejected="+std::to_string(t26.rejected)+" snapshot_bytes="+std::to_string(t26.snapshot_bytes);
        write_boot_report("performance-v26-summary",report26.c_str(),&ge_context);
#ifdef PSP_GE_V29
        const auto report29=std::string("dense_hits=")+std::to_string(ben10::v26::textures.dense_hits)+
            " dense_misses="+std::to_string(ben10::v26::textures.dense_misses)+
            " dense_entries="+std::to_string(ben10::v26::textures.dense_entries);
        write_boot_report("performance-v29-summary",report29.c_str(),&ge_context);
#endif
#endif
        const auto reasons=std::string("vertices=")+std::to_string(ge_context.fallback_vertices)+
          " batches="+std::to_string(ge_context.fallback_batches)+
          " texture_budget="+std::to_string(ge_context.fallback_texture_budget)+
          " texture_unavailable="+std::to_string(ge_context.fallback_texture_unavailable)+
          " scanout_no_geometry="+std::to_string(ge_context.scanout_no_geometry)+
          " scanout_after_fallback="+std::to_string(ge_context.scanout_after_fallback)+
          " scanout_native_failure="+std::to_string(ge_context.scanout_native_failure);
        write_boot_report("ge-v18-fallback-reasons",reasons.c_str(),&ge_context);
        write_pica_submission_report(renderer);
        write_runtime_event_report(runtime);
        std::printf("\nRuntime stopped: %s\n", runtime.stop_reason().c_str());
#ifdef PSP_V75_DMA_OVERLAP
        const auto& dma75=psp::v75::dma;
        write_boot_report("v75-dma",("direct="+std::to_string(dma75.direct)+
            " direct_bytes="+std::to_string(dma75.direct_bytes)+
            " overlapping="+std::to_string(dma75.overlapping)+
            " overlapping_bytes="+std::to_string(dma75.overlapping_bytes)+
            " staged="+std::to_string(dma75.staged)+
            " staged_bytes="+std::to_string(dma75.staged_bytes)).c_str());
#endif
        write_boot_report("runtime-stopped", runtime.stop_reason().c_str(), &ge_context);
#ifdef PSP_ISO_PLAN_V6
        if(iso) {
        const auto cache_v6=iso->cache_stats();
        const auto plan_report=std::string("planned_requests=")+std::to_string(cache_v6.planned_requests)+
            " planned_bytes="+std::to_string(cache_v6.planned_bytes)+
            " seeded_blocks="+std::to_string(cache_v6.planned_seed_blocks)+
            " hits="+std::to_string(cache_v6.hits)+" disk_reads="+std::to_string(cache_v6.disk_reads);
        write_boot_report("iso-plan-v6-summary",plan_report.c_str(),&ge_context);
        // Single bounded export, never write to SD during guest disk reads.
        if(auto *trace=std::fopen("sdmc:/3ds/psp-iso/iso-read-trace.txt","w")) {
            std::fprintf(trace,"PSP_ISO_TRACE_V6\niso_size=%llu\nboot_sha256=%s\n",
                static_cast<unsigned long long>(iso->iso_image_size()),runtime_boot_sha256.c_str());
            for(const auto &e:iso->iso_trace()) if(e.count>=2)
                std::fprintf(trace,"%llu %u\n",static_cast<unsigned long long>(e.block),static_cast<unsigned>(e.count));
            std::fclose(trace);
        }
        }
#endif
        const double tick_to_ms = 1000.0 / 268111856.0;
        const std::string runtime_summary =
            "elapsed_wall_ms=" + std::to_string(runtime_elapsed_ticks * tick_to_ms) +
            " runtime_ticks=" + std::to_string(runtime_elapsed_ticks) +
            " frames_presented=" + std::to_string(presenter.gpu_frames+presenter.scanout_frames);
        write_boot_report("runtime-timing", runtime_summary.c_str(), &ge_context);
        const auto *async_ge = dynamic_cast<const p3p3ds::ge::AsyncRenderer *>(
            &kernel.ge().renderer());
        std::uint64_t ge_records=0,ge_draws=0,ge_drains=0,ge_drain_wait=0,
                      ge_queue_wait=0,ge_busy=0;
        if(async_ge) {
            const auto &stats=async_ge->async_stats();
            ge_records=stats.records; ge_draws=stats.draws; ge_drains=stats.drains;
            ge_drain_wait=stats.drain_wait; ge_queue_wait=stats.full_wait;
            ge_busy=stats.busy.load();
        }
        const std::string ge_worker_summary =
            std::string("active=") + (async_ge && async_ge->threaded() ? "true" : "false") +
            " records=" + std::to_string(ge_records) +
            " draws=" + std::to_string(ge_draws) +
            " drains=" + std::to_string(ge_drains) +
            " drain_wait_ticks=" + std::to_string(ge_drain_wait) +
            " queue_full_wait_ticks=" + std::to_string(ge_queue_wait) +
            " worker_busy_ticks=" + std::to_string(ge_busy) +
            " batches_published=" + std::to_string(ge_context.batches_published) +
            " batches_presented=" + std::to_string(ge_context.batches_presented) +
            " batch_queue_high_water=" + std::to_string(ge_context.batch_queue_high_water);
        write_boot_report("ge-worker-summary", ge_worker_summary.c_str(), &ge_context);
#ifdef PSP_RASTER_V7
        const auto &raster_stats=kernel.ge().renderer().stats();
        const auto raster_report=std::string("span_triangles=")+std::to_string(raster_stats.raster_span_triangles)+
            " span_candidates="+std::to_string(raster_stats.raster_span_candidates)+
            " span_skipped="+std::to_string(raster_stats.raster_span_skipped)+
            " opaque_sprite_pixels="+std::to_string(raster_stats.raster_sprite_pixels);
        write_boot_report("ge-v7-raster-summary",raster_report.c_str(),&ge_context);
#endif
#ifdef PSP_GPU_FIRST_V5
        const auto v5=ben10::ge_v5_stats();
        const auto v5_report=std::string("shared_draws=")+std::to_string(v5.shared_draws)+
            " shared_vertices="+std::to_string(v5.shared_vertices)+
            " rejected_draws="+std::to_string(v5.rejected_draws)+
            " shadow_us="+std::to_string(v5.shadow_us)+
            " native_prepare_us="+std::to_string(v5.native_us)+
            " native_skipped="+std::to_string(v5.native_skipped);
        write_boot_report("ge-v5-summary",v5_report.c_str(),&ge_context);
#endif
        if(ben10::media_v670::mode)write_boot_report("v670-avc-native-row",("mode="+std::to_string(ben10::media_v670::mode)+
            " rows="+std::to_string(ben10::media_v670::rows)+" audited="+std::to_string(ben10::media_v670::audited)+
            " failures="+std::to_string(ben10::media_v670::failures)+" revoked="+std::to_string(ben10::media_v670::revoked)).c_str());
        const std::string audio_summary = std::string("ndsp_ready=") +
            (audio_ready ? "true" : "false") +
            " enqueue_calls=" + std::to_string(audio_output.enqueue_calls()) +
            " submitted_pcm_frames=" + std::to_string(audio_output.submitted_frames()) +
            " dropped_pcm_frames=" + std::to_string(audio_output.dropped_frames()) +
            " queue_full_events=" + std::to_string(audio_output.queue_full_events()) +
            " peak_busy_buffers_per_channel=" + std::to_string(audio_output.peak_busy_buffers()) +
            " pcm_queue_high_water=" + std::to_string(audio_output.pcm_queue_high_water()) +
            " audio_channel_restarts=" + std::to_string(audio_output.audio_restarts()) +
            " audio_cache_flush_failures=" + std::to_string(audio_output.cache_flush_failures()) +
            " worker_active=" + std::string(audio_output.worker_active() ? "true" : "false") +
            " worker_wall_ms=" + std::to_string(audio_output.worker_ticks() * tick_to_ms) +
            " enqueue_wall_ms=" + std::to_string(audio_output.enqueue_ticks() * tick_to_ms);
        if(ben10::atrac_detail::v690::worker.status()){
            const auto& c=ben10::atrac_detail::v690::stats;
            auto& w=ben10::atrac_detail::v690::worker;
            write_boot_report("v690-cache-prefetch-summary",("status="+std::to_string(w.status())+" core="+std::to_string(w.raw_core())+" ideal="+std::to_string(w.ideal_core())+" submitted="+std::to_string(c.submitted)+" ready="+std::to_string(c.ready)+" waited="+std::to_string(c.waited)+" unused="+std::to_string(c.unused)+" refused="+std::to_string(c.refused)+" failed="+std::to_string(c.failed)+" fallback="+std::to_string(c.fallback)).c_str());
        }
        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);
#if defined(PSP_V789_HUD_ROUTER) && defined(PSP_GE_V30)
        if(gpu30&&psp::v789::enabled.load()){
            std::string row789="frames="+std::to_string(gpu30->hud789_frames());
            for(unsigned i=0;i<gpu30->hud789_draws().size();++i)row789+=" role"+std::to_string(i)+"="+std::to_string(gpu30->hud789_draws()[i]);
            write_boot_report("v789-hud-summary",row789.c_str());
        }
#endif

#ifdef PSP_V606_EXACT_TEXTURE
        {
            const auto& t=ben10::v606::store.stats;
            write_boot_report("v606-exact-textures",("mode="+std::to_string(unsigned(ben10::v606::store.mode()))+
               " hits="+std::to_string(t.hits)+" misses="+std::to_string(t.misses)+" source_mismatches="+std::to_string(t.source_mismatches)+
               " bad_reads="+std::to_string(t.bad_reads)+" audited="+std::to_string(t.audited)+" audit_failures="+std::to_string(t.audit_failures)+
               " bytes="+std::to_string(t.bytes)+" revoked="+std::to_string(ben10::v606::store.revoked())).c_str());
        }
#endif

        {
            const auto& a=ben10::atrac_detail::v578::stats;
            if(ben10::atrac_detail::v639::enabled)write_boot_report("v639-apz",("opened="+std::to_string(ben10::atrac_detail::v639::opened)+
                " rejected="+std::to_string(ben10::atrac_detail::v639::rejected)+
                " raw_records="+std::to_string(ben10::atrac_detail::v639::raw_records)+
                " compressed_records="+std::to_string(ben10::atrac_detail::v639::compressed_records)+
                " stored_bytes="+std::to_string(ben10::atrac_detail::v639::stored_bytes)+
                " decode_failures="+std::to_string(ben10::atrac_detail::v639::decode_failures)).c_str());
            write_boot_report("v578-atrac-cache-fast",("enabled="+std::to_string(ben10::atrac_detail::v578::enabled)+
                " hits="+std::to_string(a.hits)+" bytes="+std::to_string(a.bytes)+" replay_frames="+std::to_string(a.replay_frames)+
                " fallbacks="+std::to_string(a.fallbacks)+" failures="+std::to_string(a.failures)).c_str());
        }
        write_boot_report("v476-audio-retime",audio_output.retime_stats().c_str(),&ge_context);
        write_boot_report("v819-audio-cadence",audio_output.cadence819_stats().c_str());
        {const auto&x=psp::v476::v823::stats;
            write_boot_report("v823-audio-search",("mode="+std::to_string(psp::v476::v823::mode)+
                " grains="+std::to_string(x.grains)+" candidates="+std::to_string(x.candidates)+
                " full_terms="+std::to_string(x.full_terms)+" actual_terms="+std::to_string(x.actual_terms)+
                " pruned="+std::to_string(x.pruned)+" audits="+std::to_string(x.audits)+
                " failures="+std::to_string(x.failures)+" revoked="+std::to_string(psp::v476::v823::revoked)+
                " search_ticks="+std::to_string(x.search_ticks)+" clock_pairs="+std::to_string(x.clock_pairs)+" clock_bad="+std::to_string(x.clock_bad)).c_str());}
        {const auto&x=psp::v476::v825::stats;write_boot_report("v825-packed-sad",("mode="+std::to_string(psp::v476::v825::mode)+
            " grains="+std::to_string(x.grains)+" pairs="+std::to_string(x.pairs)+" audits="+std::to_string(x.audits)+
            " failures="+std::to_string(x.failures)+" revoked="+std::to_string(psp::v476::v825::revoked)).c_str());}

#ifdef PSP_V932_AUDIO_ORDER
        {const auto&x=psp::v476::v932::stats;write_boot_report("v932-audio-order",("mode="+std::to_string(psp::v476::v932::mode)+
            " audit="+std::to_string(psp::v476::v932::audit)+" grains="+std::to_string(x.grains)+" pairs="+std::to_string(x.pairs)+
            " pruned="+std::to_string(x.pruned)+" audits="+std::to_string(x.audits)+" failures="+std::to_string(x.failures)+
            " revoked="+std::to_string(psp::v476::v932::revoked)).c_str());}
#endif
        write_boot_report("v480-audio-pool",audio_output.pool_stats().c_str(),&ge_context);
#ifdef PSP_V450_CORE3_COPY
        { // Renderer already synced/drained; no stack job outstanding.
            const auto& w=psp::v450::worker;
            write_boot_report("v450-core3-summary",("mode="+std::to_string(unsigned(psp::v450::mode))+" active="+std::to_string(psp::v450::active)+" result="+std::to_string(w.result())+" raw="+std::to_string(psp::v450::raw.load())+" ideal="+std::to_string(psp::v450::ideal.load())+" submitted="+std::to_string(w.submitted())+" refused="+std::to_string(w.refused())+" completed="+std::to_string(psp::v450::completed.load())+" work_ticks="+std::to_string(psp::v450::work_ticks.load())).c_str());
#ifdef PSP_V482_ADAPTIVE_CORE3
            const auto& b=psp::v482::balance;
            write_boot_report("v482-core3-balance",("updates="+std::to_string(b.updates)+" eligible="+std::to_string(b.eligible)+
                " share_q12="+std::to_string(b.share_q12)+" min_share="+std::to_string(b.min_share)+" max_share="+std::to_string(b.max_share)).c_str());
#endif
            psp::v450::worker.shutdown();
        }
#endif
#ifdef PSP_V446_GPU_FLUSH
        {
            const auto& path=psp::v446::path;const auto& q=path.stats;
            std::string detail="mode="+std::to_string(unsigned(path.mode))+" permitted="+std::to_string(path.permitted)+
                " revoked="+std::to_string(path.revoked)+" calls="+std::to_string(q.calls)+" bytes="+std::to_string(q.bytes)+
                " service_calls="+std::to_string(q.service_calls)+" process_calls="+std::to_string(q.process_calls)+
                " process_ok="+std::to_string(q.process_ok)+" process_failed="+std::to_string(q.process_failed)+
                " failures="+std::to_string(q.failures)+" ticks="+std::to_string(q.ticks)+" max_ticks="+std::to_string(q.max_ticks)+
                " last_process_error="+std::to_string(q.last_process_error)+" frame_calls="+std::to_string(psp::v446::frame_calls)+
                " frame_ticks="+std::to_string(psp::v446::frame_ticks)+" frame_max_ticks="+std::to_string(psp::v446::frame_max_ticks);
            for(unsigned i=0;i<6;i++)detail+=" bin"+std::to_string(i)+"="+std::to_string(q.bins[i]);
            write_boot_report("v446-gpu-flush-summary",detail.c_str(),&ge_context);
        }
#endif
#ifdef PSP_V442_AUDIO_FLUSH
        {
            const auto& path=audio_output.flush442();const auto& q=path.stats;
            std::string detail="mode="+std::to_string(unsigned(path.mode))+" permitted="+std::to_string(path.permitted)+
                " revoked="+std::to_string(path.revoked)+" calls="+std::to_string(q.calls)+" bytes="+std::to_string(q.bytes)+
                " service_calls="+std::to_string(q.service_calls)+" process_calls="+std::to_string(q.process_calls)+
                " process_ok="+std::to_string(q.process_ok)+" process_failed="+std::to_string(q.process_failed)+
                " failures="+std::to_string(q.failures)+" ticks="+std::to_string(q.ticks)+" max_ticks="+std::to_string(q.max_ticks)+
                " last_process_error="+std::to_string(q.last_process_error);
            for(unsigned i=0;i<6;i++)detail+=" bin"+std::to_string(i)+"="+std::to_string(q.bins[i]);
            write_boot_report("v442-audio-flush-summary",detail.c_str(),&ge_context);
        }
#endif
#ifdef PSP_GE_V45
        write_boot_report("v45-fast-paths", ("bulk_plain_commands="+std::to_string(psp::v41::profile.v45_bulk_commands)).c_str(), &ge_context);
#endif
    } catch (const std::exception &e) {
#ifdef PSP_GENERIC_ISO_LAUNCHER
        flush_perf_reports();
#endif
        write_boot_report("boot-error", e.what(), &ge_context);
        std::printf("\nBOOT ERROR: %s\n", e.what());
        wait_for_exit("PSP guest execution stopped because of a runtime error.");
    }

    std::filesystem::create_directories(kRoot);
    if (std::FILE *report = std::fopen(PSP_REPORT_ROOT "/ge-calibration-report.txt", "w")) {
        ben10::psp_ge_c3d_write_calibration_report(report, ge_context);
        std::fclose(report);
    }
    poe_ge_c3d_destroy(&renderer);
    if (target) { C3D_RenderTargetDelete(target); C3D_Fini(); }
    gfxExit();
    return 0;
}

