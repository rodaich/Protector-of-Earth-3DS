#include <3ds.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define CPU_ITERATIONS 5000000u
#define MEMORY_BLOCK_SIZE (256u * 1024u)
#define MEMORY_COPIES 128u
#define FRAME_TEST_COUNT 90u
#define PACING_FRAME_COUNT 120u

static u8 memory_source[MEMORY_BLOCK_SIZE];
static u8 memory_target[MEMORY_BLOCK_SIZE];
static volatile u32 benchmark_sink;

typedef struct {
    bool boost_enabled;
    double cpu_ms;
    u32 cpu_checksum;
    double memory_ms;
    double memory_mib_s;
    u32 memory_checksum;
    double framebuffer_ms;
    double framebuffer_mib_s;
    double pacing_ms;
    double average_frame_ms;
    double measured_fps;
    u16 top_width;
    u16 top_height;
    u16 bottom_width;
    u16 bottom_height;
    bool csv_saved;
} BenchmarkResults;

static double ticks_to_ms(u64 ticks) {
    // svcGetSystemTick always runs at SYSCLOCK_ARM11, even when New 3DS
    // application CPU boost is enabled. The CPU execution clock and tick
    // counter frequency are not interchangeable.
    return ((double)ticks * 1000.0) / (double)SYSCLOCK_ARM11;
}

static void run_cpu_test(BenchmarkResults *result) {
    u32 value = 0xBE1100u;
    u64 start = svcGetSystemTick();

    for (u32 i = 0; i < CPU_ITERATIONS; ++i) {
        value ^= value << 5;
        value += (i * 2654435761u) ^ (value >> 7);
        value = (value << 3) | (value >> 29);
    }

    u64 elapsed = svcGetSystemTick() - start;
    benchmark_sink = value;
    result->cpu_checksum = value;
    result->cpu_ms = ticks_to_ms(elapsed);
}

static void run_memory_test(BenchmarkResults *result) {
    for (u32 i = 0; i < MEMORY_BLOCK_SIZE; ++i)
        memory_source[i] = (u8)((i * 37u + (i >> 3)) & 0xFFu);

    u32 checksum = 0;
    u64 start = svcGetSystemTick();

    for (u32 pass = 0; pass < MEMORY_COPIES; ++pass) {
        memcpy(memory_target, memory_source, MEMORY_BLOCK_SIZE);
        checksum += memory_target[(pass * 997u) % MEMORY_BLOCK_SIZE];
        checksum ^= memory_target[(pass * 7919u) % MEMORY_BLOCK_SIZE] << (pass & 7u);
    }

    u64 elapsed = svcGetSystemTick() - start;
    result->memory_ms = ticks_to_ms(elapsed);
    result->memory_checksum = checksum;
    result->memory_mib_s = result->memory_ms > 0.0
        ? ((double)MEMORY_BLOCK_SIZE * (double)MEMORY_COPIES / (1024.0 * 1024.0)) /
          (result->memory_ms / 1000.0)
        : 0.0;
    benchmark_sink ^= checksum;
}

static void run_framebuffer_test(BenchmarkResults *result) {
    u64 total_bytes = 0;
    u64 start = svcGetSystemTick();

    for (u32 frame = 0; frame < FRAME_TEST_COUNT; ++frame) {
        u8 *top = gfxGetFramebuffer(GFX_TOP, GFX_LEFT,
                                    &result->top_width, &result->top_height);
        u8 *bottom = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT,
                                       &result->bottom_width, &result->bottom_height);
        size_t top_bytes = (size_t)result->top_width * result->top_height * 3u;
        size_t bottom_bytes = (size_t)result->bottom_width * result->bottom_height * 3u;
        u8 shade = (u8)(frame * 3u);

        memset(top, shade, top_bytes);
        memset(bottom, (u8)(255u - shade), bottom_bytes);
        total_bytes += top_bytes + bottom_bytes;

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    u64 elapsed = svcGetSystemTick() - start;
    result->framebuffer_ms = ticks_to_ms(elapsed);
    result->framebuffer_mib_s = result->framebuffer_ms > 0.0
        ? ((double)total_bytes / (1024.0 * 1024.0)) /
          (result->framebuffer_ms / 1000.0)
        : 0.0;
}

static void run_frame_pacing_test(BenchmarkResults *result) {
    gspWaitForVBlank();
    u64 start = svcGetSystemTick();
    for (u32 frame = 0; frame < PACING_FRAME_COUNT; ++frame)
        gspWaitForVBlank();
    u64 elapsed = svcGetSystemTick() - start;

    result->pacing_ms = ticks_to_ms(elapsed);
    result->average_frame_ms = result->pacing_ms / (double)PACING_FRAME_COUNT;
    result->measured_fps = result->pacing_ms > 0.0
        ? ((double)PACING_FRAME_COUNT * 1000.0) / result->pacing_ms
        : 0.0;
}

static bool save_results_csv(const BenchmarkResults *r) {
    FILE *file = fopen("sdmc:/3ds/ben10_3ds_benchmark.csv", "a");
    if (!file) return false;

    fseek(file, 0, SEEK_END);
    if (ftell(file) == 0) {
        fprintf(file, "timestamp_ms,boost_requested,cpu_ms,cpu_checksum,memory_ms,memory_mib_s,memory_checksum,framebuffer_ms,framebuffer_mib_s,pacing_ms,average_frame_ms,fps,top_width,top_height,bottom_width,bottom_height\n");
    }
    fprintf(file, "%llu,%u,%.3f,%lu,%.3f,%.3f,%lu,%.3f,%.3f,%.3f,%.3f,%.2f,%u,%u,%u,%u\n",
            (unsigned long long)osGetTime(), r->boost_enabled ? 1u : 0u,
            r->cpu_ms, r->cpu_checksum, r->memory_ms, r->memory_mib_s,
            r->memory_checksum, r->framebuffer_ms, r->framebuffer_mib_s,
            r->pacing_ms, r->average_frame_ms, r->measured_fps,
            r->top_width, r->top_height, r->bottom_width, r->bottom_height);
    fclose(file);
    return true;
}

static BenchmarkResults run_benchmarks(bool boost_enabled) {
    BenchmarkResults result = {0};
    result.boost_enabled = boost_enabled;

    osSetSpeedupEnable(boost_enabled);
    svcSleepThread(100000000ULL);

    run_cpu_test(&result);
    run_memory_test(&result);
    run_framebuffer_test(&result);
    run_frame_pacing_test(&result);
    result.csv_saved = save_results_csv(&result);
    return result;
}

static void draw_results(PrintConsole *top, const BenchmarkResults *r) {
    consoleSelect(top);
    consoleClear();
    printf("BEN 10 | 3DS HARDWARE BENCHMARK\n");
    printf("========================================\n");
    printf("Native ARM11 test, not the PSP game.\n\n");
    printf("CPU workload:       %8.2f ms\n", r->cpu_ms);
    printf("CPU checksum:       %08lX\n", (unsigned long)r->cpu_checksum);
    printf("Memory copy:        %8.2f ms\n", r->memory_ms);
    printf("Memory throughput:  %8.2f MiB/s\n", r->memory_mib_s);
    printf("Memory checksum:    %08lX\n", (unsigned long)r->memory_checksum);
    printf("\nFramebuffer fill + present (%u frames):\n", FRAME_TEST_COUNT);
    printf("Throughput:         %8.2f MiB/s\n", r->framebuffer_mib_s);
    printf("Elapsed:            %8.2f ms\n", r->framebuffer_ms);
    printf("\nVBlank pacing (%u frames):\n", PACING_FRAME_COUNT);
    printf("Average frame:      %8.3f ms\n", r->average_frame_ms);
    printf("Refresh estimate:   %8.2f FPS\n", r->measured_fps);
    printf("\nTop: %ux%u | Bottom: %ux%u\n",
           r->top_width, r->top_height, r->bottom_width, r->bottom_height);
    printf("\nBoost requested: %s\n", r->boost_enabled ? "ON (New 3DS mode)" : "OFF (base mode)");
    printf("CSV: sdmc:/3ds/ben10_3ds_benchmark.csv\n");
    printf("CSV saved: %s\n", r->csv_saved ? "YES" : "NO (check SD path)");
}

int main(void) {
    gfxInitDefault();
    PrintConsole *top = consoleInit(GFX_TOP, NULL);
    PrintConsole bottom;
    consoleInit(GFX_BOTTOM, &bottom);

    bool boost_enabled = true;
    BenchmarkResults results = run_benchmarks(boost_enabled);
    bool redraw = true;

    while (aptMainLoop()) {
        if (redraw) {
            draw_results(top, &results);
            consoleSelect(&bottom);
            consoleClear();
            printf("CONTROLS\n");
            printf("------------------------------\n");
            printf("A: Run benchmark again\n");
            printf("Y: Toggle New 3DS boost and rerun\n");
            printf("X: Save current result to CSV\n");
            printf("START: Exit\n\n");
            printf("Compare results with the same\n");
            printf("console, power state and boost.\n\n");
            printf("This test measures CPU, RAM copy,\n");
            printf("framebuffer fill and VBlank pacing.\n");
            printf("It does not measure PSP emulation\n");
            printf("or the final Citro3D renderer.\n");
            redraw = false;
        }

        hidScanInput();
        u32 down = hidKeysDown();
        if (down & KEY_START) break;
        if (down & KEY_X) {
            results.csv_saved = save_results_csv(&results);
            redraw = true;
        }
        if (down & KEY_A) {
            results = run_benchmarks(boost_enabled);
            redraw = true;
        }
        if (down & KEY_Y) {
            boost_enabled = !boost_enabled;
            results = run_benchmarks(boost_enabled);
            redraw = true;
        }
        gspWaitForVBlank();
    }

    osSetSpeedupEnable(false);
    gfxExit();
    return 0;
}
