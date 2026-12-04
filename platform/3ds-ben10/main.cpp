#include <3ds.h>
#include <citro3d.h>
#include <3ds/ndsp/ndsp.h>
#include <3ds/ndsp/channel.h>

#include "psp_ge_c3d_startup.hpp"
#include "ben10_sha256.hpp"
#include "psprecomp/elf32.hpp"
#include "psprecomp/runtime.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "p3p3ds/input.hpp"
#include "p3p3ds/interpreter.hpp"
#include "p3p3ds/vfs.hpp"
#include "p3p3ds/hle/threadman.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <filesystem>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

namespace psprecomp {
void register_generated_functions(Runtime &runtime);
void apply_generated_patches(GuestMemory &memory);
}

extern "C" {
u32 __stacksize__ = 1024u * 1024u;
// Let libctru size both heaps from the process resource limit at runtime.
// Fixed 48 MiB + 12 MiB reservations can exceed the Homebrew Launcher
// commit budget and trigger USERBREAK_PANIC inside __system_allocateHeaps.
// Zero selects libctru's adaptive split, including its 96 MiB app-heap cap.
u32 __ctru_heap_size = 0u;
u32 __ctru_linear_heap_size = 0u;
}

namespace {
constexpr const char *kRoot = "sdmc:/3ds/ben10";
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
constexpr std::uint32_t kTransferFlags =
    GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) |
    GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) |
    GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) |
    GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO);

class ConsoleInput final : public p3p3ds::input::InputSource {
public:
    p3p3ds::input::PadState sample(std::uint64_t) override { return pad; }
    void poll() {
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
        if (held & KEY_R) pad.buttons |= RTrigger;
        circlePosition pos{};
        hidCircleRead(&pos);
        // Circle Pad reports approximately -156..156. Expand that full
        // physical range to PSP SceCtrlData's 0..255 range (128=center);
        // preserve the native Y sign used by libctru's HID coordinates.
        pad.analog_x = static_cast<std::uint8_t>(
            std::clamp(128 + (static_cast<int>(pos.dx) * 127) / 156, 0, 255));
        pad.analog_y = static_cast<std::uint8_t>(
            std::clamp(128 + (static_cast<int>(pos.dy) * 127) / 156, 0, 255));
    }
    p3p3ds::input::PadState pad{};
};

class NdspAudioOutput {
public:
    static constexpr std::size_t kChannelCount = 9u; // 8 sceAudio channels + SRC channel 8
    static constexpr std::size_t kBufferCount = 16u;
    static constexpr std::size_t kFramesPerBuffer = 4096u;

    bool initialize() {
        if (R_FAILED(ndspInit())) return false;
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
        return true;
    }

    void enqueue(unsigned channel, std::uint64_t, const std::vector<std::int16_t> &stereo) {
        if (!initialized_ || !samples_ || stereo.empty() || channel >= kChannelCount) return;
        const std::size_t frames = stereo.size() / 2u;
        std::size_t cursor = 0u;
        while (cursor < frames) {
            std::size_t slot = kBufferCount;
            for (std::size_t n = 0; n < kBufferCount; ++n) {
                const std::size_t candidate = (next_slot_[channel] + n) % kBufferCount;
                const auto status = wave_[channel][candidate].status;
                if (status == NDSP_WBUF_FREE || status == NDSP_WBUF_DONE) {
                    slot = candidate;
                    break;
                }
            }
            if (slot == kBufferCount) {
                dropped_frames_ += frames - cursor;
                break;
            }
            const std::size_t count = std::min(kFramesPerBuffer, frames - cursor);
            const std::size_t channel_offset = channel * kBufferCount * kFramesPerBuffer * 2u;
            auto *destination = samples_ + channel_offset + slot * kFramesPerBuffer * 2u;
            std::memcpy(destination, stereo.data() + cursor * 2u,
                        count * 2u * sizeof(std::int16_t));
            auto &buffer = wave_[channel][slot];
            buffer.data_pcm16 = destination;
            buffer.nsamples = static_cast<u32>(count);
            buffer.looping = false;
            buffer.status = NDSP_WBUF_FREE;
            buffer.next = nullptr;
            ndspChnWaveBufAdd(static_cast<int>(channel), &buffer);
            next_slot_[channel] = (slot + 1u) % kBufferCount;
            cursor += count;
        }
    }

    std::uint64_t dropped_frames() const noexcept { return dropped_frames_; }

    void shutdown() {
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
    std::array<std::array<ndspWaveBuf, kBufferCount>, kChannelCount> wave_{};
    std::array<std::size_t, kChannelCount> next_slot_{};
    std::int16_t *samples_{};
    std::uint64_t dropped_frames_{};
    bool initialized_{};
};

std::vector<std::uint8_t> read_source(const std::shared_ptr<const p3p3ds::vfs::Source> &source);

std::string find_iso() {
    std::error_code ec;
    const std::filesystem::path root(kRoot);
    if (!std::filesystem::exists(root, ec)) return {};
    for (const auto &entry : std::filesystem::directory_iterator(root, ec)) {
        if (!entry.is_regular_file(ec)) continue;
        auto ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (ext != ".iso") continue;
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
    }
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
    if (FILE *file = std::fopen("sdmc:/3ds/ben10/boot-report.txt", "a")) {
        std::fprintf(file, "stage=%s\ndetail=%s\n", stage, detail ? detail : "");
        if (ge) ben10::psp_ge_c3d_write_calibration_report(file, *ge);
        std::fclose(file);
    }
}

void reset_boot_report() {
    std::filesystem::create_directories(std::string(kRoot));
    if (FILE *file = std::fopen("sdmc:/3ds/ben10/boot-report.txt", "w")) {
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
    if (FILE *file = std::fopen("sdmc:/3ds/ben10/boot-report.txt", "a")) {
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
    if (FILE *file = std::fopen("sdmc:/3ds/ben10/boot-report.txt", "a")) {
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

void wait_for_exit(const char *message) {
    std::printf("\n%s\n\nPress START to exit.\n", message);
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        gspWaitForVBlank();
    }
}
}

int main() {
    osSetSpeedupEnable(true);
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, nullptr);
    reset_boot_report();
    write_boot_report("startup", "CIA/3DSX process entered main(); initializing native services.");
    std::printf("BEN 10 PSP2CTR — native runtime\n");
    std::printf("Place your ULUS10307 ISO in %s\n\n", kRoot);

    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
        wait_for_exit("Citro3D initialization failed.");
        gfxExit();
        return 1;
    }
    C3D_RenderTarget *target = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    if (!target) {
        wait_for_exit("Could not create the top-screen render target.");
        C3D_Fini(); gfxExit(); return 1;
    }
    C3D_RenderTargetSetOutput(target, GFX_TOP, GFX_LEFT, kTransferFlags);

    PoeGeC3DRenderer renderer{};
    if (!poe_ge_c3d_init(&renderer, 65536u)) {
        wait_for_exit("Could not initialize the Ben 10 PICA200 renderer.");
        C3D_RenderTargetDelete(target); C3D_Fini(); gfxExit(); return 1;
    }
    ben10::PspGeC3DStartupContext ge_context{};
    ge_context.renderer = &renderer;
    ge_context.target_width = 400;
    ge_context.target_height = 240;
    ge_context.depth_test = 1;

    try {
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
        const std::uint32_t entry = elf.runtime_entry(kLoadBase);

        psprecomp::Runtime runtime;
        // Bounded hardware telemetry: resolved HLE calls, unresolved imports,
        // and exact Allegrex BREAK sites are persisted after guest execution.
        runtime.frontier_diagnostics = true;
        runtime.event_budget = 768u;
        runtime.event_type_limits["hle_hit"] = 256u;
        runtime.event_type_limits["missing_hle"] = 128u;
        runtime.event_type_limits["allegrex_break"] = 64u;
        runtime.event_type_limits["unsupported_instruction"] = 64u;
        runtime.event_type_limits["stop"] = 8u;
        runtime.event_type_limits["guest_transfer"] = 0u;
        p3p3ds::KernelState kernel;
        NdspAudioOutput audio_output;
        const bool audio_ready = audio_output.initialize();
        if (audio_ready) {
            kernel.audio().set_sink([&audio_output](unsigned channel, std::uint64_t start_us,
                const std::vector<std::int16_t> &pcm) {
                audio_output.enqueue(channel, start_us, pcm);
            });
        } else {
            std::printf("WARNING: NDSP audio initialization failed; continuing without PCM output.\n");
        }
        const auto relocation = elf.load_and_relocate(runtime.memory(), kLoadBase);
        if (relocation.total == 0u || relocation.unsupported != 0u || relocation.invalid != 0u)
            throw std::runtime_error("BOOT.BIN relocation validation failed; refusing to start guest code.");
        const auto module = elf.find_module_info(runtime.memory(), kLoadBase);
        if (!module) {
            throw std::runtime_error(
                "Could not locate a valid 52-byte SceModuleInfo in any loaded PT_LOAD or named section. "
                "Relocations completed, but PRX module metadata discovery failed.");
        }
        if (module->gp == 0u) {
            // Preserve evidence from the on-disk PRX and its relocation table.
            // A zero in the loaded field can mean either the source GP was zero
            // or the R_MIPS_32 relocation for this exact word was not applied.
            std::uint32_t raw_gp = 0u;
            std::uint32_t gp_file_offset = 0xFFFFFFFFu;
            std::uint32_t gp_reloc_count = 0u;
            std::uint32_t gp_reloc_type = 0xFFFFFFFFu;
            std::uint32_t gp_reloc_patch_segment = 0xFFFFFFFFu;
            std::uint32_t gp_reloc_target_segment = 0xFFFFFFFFu;
            for (std::size_t i = 0; i < elf.segments().size(); ++i) {
                const auto &segment = elf.segments()[i];
                if (segment.type != 1u) continue;
                const std::uint32_t runtime_start = elf.segment_runtime_address(i, kLoadBase);
                if (module->address < runtime_start) continue;
                const std::uint32_t delta = module->address - runtime_start;
                if (delta > segment.file_size || 52u > segment.file_size - delta) continue;
                gp_file_offset = segment.offset + delta + 32u;
                if (gp_file_offset <= boot_bytes.size() && boot_bytes.size() - gp_file_offset >= 4u)
                    raw_gp = read_le32(boot_bytes, gp_file_offset);
                break;
            }
            for (const auto &site : elf.relocation_sites(kLoadBase)) {
                if (site.patch_address != module->address + 32u) continue;
                ++gp_reloc_count;
                gp_reloc_type = site.type;
                gp_reloc_patch_segment = site.patch_segment;
                gp_reloc_target_segment = site.target_segment;
            }
            char message[320]{};
            std::snprintf(message, sizeof(message),
                "SceModuleInfo '%s' at 0x%08lX has loaded GP=0. source_gp=0x%08lX "
                "gp_file_offset=0x%08lX gp_reloc_count=%lu gp_reloc_type=0x%08lX "
                "patch_segment=%lu target_segment=%lu load_base=0x%08lX. "
                "No GP was guessed or rebased.",
                module->name.c_str(), static_cast<unsigned long>(module->address),
                static_cast<unsigned long>(raw_gp), static_cast<unsigned long>(gp_file_offset),
                static_cast<unsigned long>(gp_reloc_count), static_cast<unsigned long>(gp_reloc_type),
                static_cast<unsigned long>(gp_reloc_patch_segment),
                static_cast<unsigned long>(gp_reloc_target_segment),
                static_cast<unsigned long>(kLoadBase));
            throw std::runtime_error(message);
        }
        if ((module->gp & 3u) != 0u || !runtime.memory().contains(module->gp, 4u)) {
            char message[224]{};
            std::snprintf(message, sizeof(message),
                "SceModuleInfo '%s' at 0x%08lX has GP=0x%08lX, which is unaligned or outside mapped PSP GuestMemory. "
                "No speculative rebasing was applied.",
                module->name.c_str(), static_cast<unsigned long>(module->address),
                static_cast<unsigned long>(module->gp));
            throw std::runtime_error(message);
        }
        if (!runtime.memory().contains(kStackBase, kStackSize))
            throw std::runtime_error("PSP guest memory does not contain the configured root stack.");
        runtime.memory().zero(kStackBase, kStackSize);
        runtime.cpu().gpr[26] = kStackPointer;
        runtime.cpu().gpr[28] = module->gp;
        runtime.cpu().gpr[29] = kStackPointer;
        runtime.cpu().gpr[30] = kStackPointer;
        runtime.cpu().gpr[31] = kThreadReturn;

        psprecomp::apply_generated_patches(runtime.memory());
        psprecomp::register_generated_functions(runtime);
        if (runtime.function_count() == 0u)
            throw std::runtime_error("No AOT functions were linked into the 3DS executable.");

        kernel.umd().set_medium_present(true);
        kernel.io().mount("disc0:", iso);
        write_boot_report("disc0-mounted", "PSP UMD filesystem mounted as disc0:.");
        std::filesystem::create_directories(std::string(kRoot) + "/ms0/PSP/SAVEDATA");
        kernel.io().mount("ms0:", std::make_shared<p3p3ds::vfs::HostFileSystem>(std::string(kRoot) + "/ms0"), true);
        write_boot_report("ms0-mounted", "Writable PSP memory stick mounted under sdmc:/3ds/ben10/ms0.");
        kernel.savedata().root = std::string(kRoot) + "/ms0/PSP/SAVEDATA";
        kernel.threads().init_root_thread("root", entry, kStackPointer, module->gp);

        std::set<std::uint32_t> stubs;
        std::vector<std::tuple<std::string, std::uint32_t, std::uint32_t>> imports;
        for (const auto &import : elf.scan_imports(runtime.memory(), *module)) {
            stubs.insert(import.stub_address);
            imports.emplace_back(import.library, import.nid, import.stub_address);
        }
        write_boot_import_report(iso_path, runtime_boot_sha256, entry, module->gp,
            relocation, runtime.function_count(), imports);
        kernel.modules().set_host_imports(std::move(imports));
        kernel.threads().set_import_stubs(std::move(stubs));

        auto input = std::make_shared<ConsoleInput>();
        kernel.input().source = input;
        if (!ben10::register_psp_hle_modules_citro3d(runtime, kernel, ge_context))
            throw std::runtime_error("Could not register the Ben 10 GE-to-PICA200 HLE renderer.");
        static p3p3ds::Interpreter interpreter;
        p3p3ds::install_interpreter_fallback(&interpreter);

        std::uint64_t previous_vblank_ms = osGetTime();
        bool frame_open = poe_ge_c3d_begin_frame(&renderer, target) != 0;
        if (!frame_open) throw std::runtime_error("Could not begin the first PICA200 frame.");
        C3D_RenderTargetClear(target, C3D_CLEAR_ALL, 0x000000FFu, 0);

        kernel.display().on_vblank = [&](const p3p3ds::hle::DisplayFramebufInfo &) {
            if (frame_open) {
                poe_ge_c3d_end_frame(&renderer);
                frame_open = false;
            }
            const std::uint64_t now_ms=osGetTime();
            if(now_ms>=previous_vblank_ms) ge_context.performance.record_frame_interval(static_cast<double>(now_ms-previous_vblank_ms));
            previous_vblank_ms=now_ms;
            poe_ge_c3d_set_performance_mode(&renderer,ge_context.performance.performance_mode()?1:0);
            input->poll();
            if (!aptMainLoop()) {
                runtime.stop("Application closed by HOME menu.");
                throw psprecomp::FrontierHalt{};
            }
            if ((hidKeysHeld() & (KEY_START | KEY_SELECT)) == (KEY_START | KEY_SELECT)) {
                runtime.stop("Quit by START+SELECT.");
                throw psprecomp::FrontierHalt{};
            }
            gspWaitForVBlank();
            if (aptMainLoop()) {
                frame_open = poe_ge_c3d_begin_frame(&renderer, target) != 0;
                if (frame_open) C3D_RenderTargetClear(target, C3D_CLEAR_ALL, 0x000000FFu, 0);
            }
        };

        std::printf("ISO: %s\n", iso_path.c_str());
        std::printf("BOOT.BIN SHA-256: %s\n", runtime_boot_sha256.c_str());
        std::printf("AOT functions: %lu\n", static_cast<unsigned long>(runtime.function_count()));
        std::printf("PSP entry: 0x%08lX  GP: 0x%08lX\n",
            static_cast<unsigned long>(entry), static_cast<unsigned long>(module->gp));
        std::printf("Imports: %lu\n", static_cast<unsigned long>(kernel.modules().host_imports().size()));
        std::printf("Renderer: GE HLE -> PICA200 (top screen)\n");
        std::printf("START+SELECT exits.\n\n");
        write_boot_report("runtime-starting", "AOT/HLE/GE initialized.", &ge_context);
        try { runtime.run(entry, ~0ull); }
        catch (const psprecomp::FrontierHalt &) {}
        if (frame_open) poe_ge_c3d_end_frame(&renderer);
        write_runtime_event_report(runtime);
        std::printf("\nRuntime stopped: %s\n", runtime.stop_reason().c_str());
        write_boot_report("runtime-stopped", runtime.stop_reason().c_str(), &ge_context);
        const std::string audio_summary = std::string("ndsp_ready=") +
            (audio_ready ? "true" : "false") + " dropped_pcm_frames=" +
            std::to_string(audio_output.dropped_frames());
        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);
    } catch (const std::exception &e) {
        write_boot_report("boot-error", e.what(), &ge_context);
        std::printf("\nBOOT ERROR: %s\n", e.what());
        wait_for_exit("The game did not reach the guest runtime.");
    }

    std::filesystem::create_directories(kRoot);
    if (std::FILE *report = std::fopen("sdmc:/3ds/ben10/ge-calibration-report.txt", "w")) {
        ben10::psp_ge_c3d_write_calibration_report(report, ge_context);
        std::fclose(report);
    }
    poe_ge_c3d_destroy(&renderer);
    C3D_RenderTargetDelete(target);
    C3D_Fini();
    gfxExit();
    return 0;
}
