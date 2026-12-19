#include "../../runtime/ben10/psp_dirty56.hpp"
#ifdef PSP_GE_V48
#include "../../runtime/ben10/psp_v48.hpp"
#endif
#include <3ds.h>
#include <citro3d.h>
#include <3ds/ndsp/ndsp.h>
#include <3ds/ndsp/channel.h>
#include <3ds/services/apt.h>
#include <3ds/allocator/mappable.h>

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
#include "psp_media_v15.hpp"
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
#endif
#endif
#include "psp_memory_layout.hpp"
#include "ben10_sha256.hpp"
#include "ge_worker_launch.hpp"
#include "savedata_picker.hpp"
#include "p3p3ds/hle/savedata.hpp"
#include "psprecomp/elf32.hpp"
#include "psprecomp/runtime.hpp"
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
extern char *fake_heap_start;
extern char *fake_heap_end;

void __system_allocateHeaps(void) {
    constexpr u32 MiB = 1024u * 1024u;
    constexpr u32 reserve = 4u * MiB;
    constexpr u32 app_cap = 72u * MiB;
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
    u32 linear = budget / 6u;
    if (linear > linear_cap) linear = linear_cap;
#if defined(PSP_GE_V33) && defined(PSP_GENERIC_AOT_PICA200)
    // Expand linear memory only if at least 64 MiB remains for guest RAM,
    // AOT/HLE services, audio and general allocations. Small apps retain V32.
    constexpr u32 v33_app_floor=64u*MiB, v33_linear_cap=20u*MiB;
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
    void load_replay(const char *path) {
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
    void poll(std::uint64_t frame=0) {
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
        const auto physical=pad;
        auto scripted=replay?replay->sample(frame):p3p3ds::input::PadState{};
        pressed=scripted.buttons & ~prior_script.buttons;
        prior_script=scripted;
        pad.buttons|=scripted.buttons;
        if(physical.analog_x==128 && physical.analog_y==128){pad.analog_x=scripted.analog_x;pad.analog_y=scripted.analog_y;}
        if(replay && !(pad==prior_pad)){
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
    static constexpr std::size_t kPendingCount = 32u;

    bool initialize() {
        const Result result=ndspInit();
        if (R_FAILED(result)) {
            std::printf("[NDSP] init failed: %08lX\n",static_cast<unsigned long>(result));
            return false;
        }
        initialized_ = true;
        const std::size_t sample_count = kChannelCount * kBufferCount *
            kFramesPerBuffer * 2u;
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
        if (!worker_active_) {
            submit(channel,stereo);
            enqueue_ticks_ += svcGetSystemTick() - started;
            return;
        }
        const std::size_t frames=stereo.size()/2u;
        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            if(queue_count_==kPendingCount) {
                ++queue_full_events_;
                dropped_frames_+=frames;
                enqueue_ticks_+=svcGetSystemTick()-started;
                return;
            }
            auto &slot=pending_[queue_tail_];
            slot.channel=channel;
            slot.start_us=start_us;
            slot.stereo=stereo;
            queue_tail_=(queue_tail_+1u)%kPendingCount;
            ++queue_count_;
            queue_high_water_=std::max<std::uint32_t>(queue_high_water_,queue_count_);
        }
#ifdef PSP_GE_V45
        LightEvent_Signal(&queue_event_);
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
    std::uint64_t queue_full_events() const noexcept { return queue_full_events_.load(); }
    std::uint64_t enqueue_ticks() const noexcept { return enqueue_ticks_.load(); }
    std::uint32_t peak_busy_buffers() const noexcept { return peak_busy_buffers_; }
    std::uint32_t pcm_queue_high_water() const noexcept { return queue_high_water_; }
    bool worker_active() const noexcept { return worker_started_; }
    std::uint64_t worker_ticks() const noexcept { return worker_ticks_.load(); }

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
            {
                std::lock_guard<std::mutex> lock(queue_mutex_);
                if(queue_count_) {
#ifdef PSP_GE_V45
                    auto& slot=pending_[queue_head_];
                    chunk.channel=slot.channel;chunk.start_us=slot.start_us;
                    chunk.stereo.clear();
                    chunk.stereo.swap(slot.stereo);
#else
                    chunk=std::move(pending_[queue_head_]);
                    pending_[queue_head_]=PcmChunk{};
#endif
                    queue_head_=(queue_head_+1u)%kPendingCount;
                    --queue_count_;
                    have=true;
                } else if(stopping_) {
                    break;
                }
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
            submit(chunk.channel,chunk.stereo);
            worker_ticks_+=svcGetSystemTick()-started;
        }
    }
    void submit(unsigned channel,const std::vector<std::int16_t> &stereo) {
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
        if(submitted_channel_[channel] && rates_[channel].update(busy_before))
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
            const std::size_t count=std::min(kFramesPerBuffer,frames-cursor);
            const std::size_t channel_offset=channel*kBufferCount*kFramesPerBuffer*2u;
            auto *destination=samples_+channel_offset+slot*kFramesPerBuffer*2u;
            std::memcpy(destination,stereo.data()+cursor*2u,
                count*2u*sizeof(std::int16_t));
#ifdef PSP_GE_V45
            // NDSP reads physical memory: WaveBufAdd only queues descriptors.
            // Flush precisely the bytes written before handing them to DSP.
            if(R_FAILED(DSP_FlushDataCache(destination,static_cast<u32>(count*2u*sizeof(std::int16_t))))) {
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
    }

#ifdef PSP_GE_V48
#ifdef PSP_GE_V53
    std::array<std::uint64_t,kChannelCount> last53_{};
#endif
    std::array<psp::v48::Rate,kChannelCount> rates_{};
#endif
    std::array<std::array<ndspWaveBuf,kBufferCount>,kChannelCount> wave_{};
    std::array<std::size_t,kChannelCount> next_slot_{};
    std::array<PcmChunk,kPendingCount> pending_{};
    std::mutex queue_mutex_;
#ifdef PSP_GE_V45
    LightEvent queue_event_{};
    std::array<bool,kChannelCount> submitted_channel_{};
#endif
    std::atomic<std::uint64_t> audio_restarts_{},cache_flush_failures_{};
    std::size_t queue_head_{},queue_tail_{},queue_count_{};
    std::uint32_t queue_high_water_{};
    Thread worker_{};
    std::int16_t *samples_{};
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
    if (perf_report_live) { write_boot_report("guest-vblank",detail.c_str()); return; }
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
    osSetSpeedupEnable(true);
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, nullptr);
    reset_boot_report();
#ifdef PSP_GE_V41
    write_boot_report("build-identity", "version=" PSP_BUILD_VERSION " commit=" PSP_BUILD_COMMIT);
#endif
#ifdef PSP_GE_V45
    write_boot_report("v45-runtime", "Event-driven recycled PCM queue; explicit DSP cache flush; exact GE register runs; two-way AOT dispatch.");
#endif
    write_boot_report("native-build", "Runner compiled with the PSPRecomp module-info discovery/GP-zero compatibility patch enabled.");
    write_boot_report("startup", "CIA/3DSX process entered main(); initializing native services.");
#ifdef PSP_GENERIC_ISO_LAUNCHER
    report_new3ds_cpu_profile();
#endif
#ifdef PSP_GENERIC_ISO_LAUNCHER
#ifdef PSP_GENERIC_AOT
#ifdef PSP_GE_V55
    std::printf("V56 | New 3DS | ARM11 AOT\n");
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
        write_boot_report("kernel-create-complete", "Emulated kernel services initialized.");
        NdspAudioOutput audio_output;
        std::printf("[BOOT] Starting NDSP audio...\n");
        write_boot_report("ndsp-init-start", "Initializing native DSP audio output.");
        const bool audio_ready = audio_output.initialize();
        write_boot_report("ndsp-init-complete", audio_ready ? "DSP ready" : "DSP unavailable; continuing silently");
#if defined(PSP_GE_V39) && defined(PSP_GENERIC_ISO_LAUNCHER)
        bool prefetch_enabled=direct_gpu && BEN10_GE_WORKER_MODE==0;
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
        const auto layout=ben10::configure_guest_memory(kernel,elf,kLoadBase);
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
#ifdef PSP_GE_V33
        std::uint64_t v33_preload_ticks=0;
#endif
        if(direct_gpu) {
            // No async GE thread: Citro3D runs on this thread only. The audio
            // worker remains separate. The backend retains both PSP color targets.
            ben10::register_psp_hle_modules(runtime,kernel,nullptr,nullptr,nullptr,nullptr,{});
            auto native=std::make_unique<p3p3ds::n3ds::GpuRenderer>();
            gpu30=native.get();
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
            kernel.ge().set_renderer(std::move(native));
            runtime.memory().vram_write_observer=[gpu30](std::uint32_t address,std::size_t bytes) {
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
        std::uint64_t input56=0,callback56=0, guest_vblanks = 0;
#ifdef PSP_GE_V32
        // Optional reproducible guest-clock stop, only when a diagnostic file exists.
        unsigned v32_stop_vblank=0;
        if(FILE* f=std::fopen(PSP_REPORT_ROOT "/v32-qa-stop-vblank.txt","rb")){
            unsigned limit=0;
            if(std::fscanf(f,"%u",&limit)==1 && limit>=120 && limit<=20000) v32_stop_vblank=limit;
            std::fclose(f);
        }
#endif
        std::uint32_t perf_last_video_frames=0;
#ifdef PSP_GE_V46
        psp::v41::profile.time_ge=true;
        auto last_ge_ns=psp::v41::profile.ge_ns;
        std::uint64_t last_flip=0,slow_flips=0,total_flips=0,max_flip_us=0;
        std::uint64_t last_present_count=0;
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
        write_boot_report("frame-pacing-profile", legacy_pacing ?
            "Legacy host VBlank waits enabled; timed callback stages enabled." :
            "Skip redundant host VBlank wait only after a late successful PICA200 frame; timed callback stages enabled.");
#endif
#if defined(PSP_GE_V28) && defined(PSP_GENERIC_ISO_LAUNCHER)
        ben10::v28::Progress progress28;
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/v28-stall-diagnostics.flag","rb")){
            std::fclose(flag);progress28.enabled=true;
        }
#endif
        kernel.display().on_vblank = [&](const p3p3ds::hle::DisplayFramebufInfo &info) {
#ifdef PSP_GENERIC_ISO_LAUNCHER
            const auto callback_begin=svcGetSystemTick();
            perf_guest_ticks+=callback_begin-perf_last_callback_end;
            ++guest_vblanks;
#endif
            // Fence the GE worker before touching guest framebuffer memory.
            kernel.ge().renderer().sync();
            kernel.ge().renderer().drain();
#ifdef PSP_GENERIC_ISO_LAUNCHER
            const auto ge_end=svcGetSystemTick();
            perf_ge_ticks+=ge_end-callback_begin;
#endif
            const auto presentation=present_guest(info);
#ifdef PSP_GENERIC_ISO_LAUNCHER
            perf_present_ticks+=svcGetSystemTick()-ge_end;
#ifdef PSP_GE_V46
            const auto count46=presenter.gpu_frames+presenter.scanout_frames;
            if(count46!=last_present_count) {
                const auto tick=svcGetSystemTick();
                if(last_flip) {
                    const std::uint64_t us=(tick-last_flip)*1000000ull/268111856ull;
                    max_flip_us=std::max(max_flip_us,us);
                    ++total_flips;if(us>50000u)++slow_flips;
                }
                last_flip=tick;last_present_count=count46;
            }
#endif
#ifdef PSP_GE_V28
            if(progress28.enabled) {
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
                }
            }
#endif
#endif
            const std::uint64_t now_ms=osGetTime();
            if(now_ms>=previous_vblank_ms) ge_context.performance.record_frame_interval(static_cast<double>(now_ms-previous_vblank_ms));
            previous_vblank_ms=now_ms;
            if(!direct_gpu) poe_ge_c3d_set_performance_mode(&renderer,ge_context.performance.performance_mode()?1:0);
            const auto before56=svcGetSystemTick();
            input->poll(guest_vblanks);
            input56+=svcGetSystemTick()-before56;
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
            if (!aptMainLoop()) {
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
            const auto wait_begin=svcGetSystemTick();
            bool requires_refresh=presentation!=ben10::PspPresentationResult::gpu;
#if defined(PSP_GE_V43) && defined(PSP_V42_FAST)
            // A preserved frame has no new scanout buffer; waiting while
            // already late only delays guest logic. CPU scanout still waits.
            if(presentation==ben10::PspPresentationResult::preserved) requires_refresh=false;
#endif
#ifdef PSP_GE_V48
            const bool early=pacer48.early(wait_begin,host_vblank_ticks);
#else
            const bool early=wait_begin-perf_last_callback_end < host_vblank_ticks;
#endif
            if (legacy_pacing || requires_refresh || early) {
                gspWaitForVBlank();
                perf_wait_ticks+=svcGetSystemTick()-wait_begin;
            } else {
                ++perf_wait_skipped;
            }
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
                    " audio_worker_active=" + std::to_string(audio_output.worker_active()?1:0) +
                    " guest_stdout_calls=" + std::to_string(guest_log.calls) +
                    " guest_stdout_suppressed=" + std::to_string(guest_log.suppressed);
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
                perf_guest_ticks=perf_ge_ticks=perf_present_ticks=perf_wait_ticks=0;
                perf_wait_skipped=perf_samples=0;
                const auto heap = mallinfo();
                detail += " heap_capacity=" + std::to_string(__ctru_heap_size) +
                    " heap_used=" + std::to_string(heap.uordblks) +
                    " heap_free=" + std::to_string(heap.fordblks) +
                    " linear_free=" + std::to_string(linearSpaceFree()) +
                    " audio_ready=" + std::to_string(audio_ready?1:0) +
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
                last_ge_ns=ge_now;total_flips=slow_flips=max_flip_us=0;
#endif
                detail+=" revision=V56 input_ticks="+std::to_string(input56)+" callback_ticks="+std::to_string(callback56)
                    +" flush_sent="+std::to_string(psp::v56::Dirty::sent)+" flush_span="+std::to_string(psp::v56::Dirty::span)
                    +" flush_calls="+std::to_string(psp::v56::Dirty::calls);
                input56=callback56=0;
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
            callback56+=perf_last_callback_end-callback_begin;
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
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/hot-pc-profile.flag","rb")) {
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
        if(FILE *flag=std::fopen(PSP_REPORT_ROOT "/hot-pc-time-profile.flag","rb")) {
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
#ifdef PSP_GENERIC_ISO_LAUNCHER
        flush_perf_reports();
#ifdef PSP_GE_V41
#ifdef PSP_GE_V46
#ifdef PSP_GE_V53
#ifdef PSP_GE_V54
#ifdef PSP_GE_V55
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
        const auto& v41=psp::v41::profile;
        const auto v41_report=std::string("plain_commands=")+std::to_string(v41.plain_commands)+
            " clut_bulk="+std::to_string(v41.clut_bulk)+" clut_reuse="+std::to_string(v41.clut_reuse)+" degenerate_candidates="+std::to_string(v41.degenerate)+
            " ge_ns="+std::to_string(v41.ge_ns)+" ge_pumps="+std::to_string(v41.ge_pumps)+
            " dispatch_samples="+std::to_string(v41.seq/256u)+" dropped="+std::to_string(v41.dropped);
        write_boot_report("v41-ge-time-summary",v41_report.c_str());
        if(v41.enabled)if(FILE *f=std::fopen(PSP_REPORT_ROOT "/hot-pc-time-profile.txt","wb")) {
            v41.write(f,runtime_boot_sha256.c_str());std::fclose(f);
        }
#endif
        const auto stats = "instructions=" + std::to_string(interpreter.executed()) +
            " interpreter_entries=" + std::to_string(interpreter.entries());
        write_boot_report("interpreter-summary", stats.c_str(), &ge_context);
        p3p3ds::install_interpreter_fallback(nullptr);
#endif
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
#ifdef PSP_GE_V38
            const auto large=gpu30->large_geometry_stats();
            const auto v38=std::string("candidates=")+std::to_string(large.candidates)+
                " hits="+std::to_string(large.hits)+" misses="+std::to_string(large.misses)+
                " blocked="+std::to_string(large.blocked)+" bypasses="+std::to_string(large.bypasses)+
                " too_large="+std::to_string(large.too_large)+" raw_missing="+std::to_string(large.raw_missing)+
                " bytes_reused="+std::to_string(large.bytes_reused)+" bytes_written="+std::to_string(large.bytes_written);
            write_boot_report("v38-medium-geometry-summary",v38.c_str());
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
        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);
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

