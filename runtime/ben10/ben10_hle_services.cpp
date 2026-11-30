#include "ben10_hle_services.hpp"

#include "p3p3ds/kernel_state.hpp"
#include "psprecomp/runtime.hpp"

#include <chrono>
#include <cstdint>

namespace ben10 {
namespace {

constexpr std::uint32_t kSuccess = 0u;
constexpr std::uint32_t kIllegalAddress = 0x80000103u;
// PSP SceRtcTick is measured in microseconds since 0001-01-01.
// The shared P3P3DS virtual clock starts at 2008-01-01 UTC.
constexpr std::uint64_t kPspEpochOffsetUs = 62135596800000000ull;
constexpr std::int64_t kVirtualEpochUnixSeconds = 1199145600ll;

template <typename Memory>\nvoid store_u16(Memory &memory, std::uint32_t address, std::uint16_t value) {
    memory.store8(address, static_cast<std::uint8_t>(value & 0xFFu));
    memory.store8(address + 1u, static_cast<std::uint8_t>((value >> 8) & 0xFFu));
}

template <typename Memory>\nvoid store_u64(Memory &memory, std::uint32_t address, std::uint64_t value) {
    memory.store32(address, static_cast<std::uint32_t>(value & 0xFFFFFFFFu));
    memory.store32(address + 4u, static_cast<std::uint32_t>(value >> 32));
}

} // namespace

void register_extra_psp_hle_services(psprecomp::Runtime &runtime, p3p3ds::KernelState &kernel) {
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

    // ThreadManForUser::sceKernelGetSystemTime returns a 64-bit microsecond
    // count in v0/v1, driven by the same deterministic virtual clock as threads.
    runtime.register_hle("ThreadManForUser", 0xDB738F35u,
        [&kernel](psprecomp::Runtime &, psprecomp::AllegrexContext &ctx) {
            const auto value = kernel.threads().now();
            ctx.set_gpr(2, static_cast<std::uint32_t>(value & 0xFFFFFFFFu));
            ctx.set_gpr(3, static_cast<std::uint32_t>(value >> 32));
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
