/* Native service compatibility fixture. Uses only synthetic data and sound. */
#include <3ds.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>

#define ROOT "sdmc:/3ds/arm11-services-selftest"
#define REPORT ROOT "/report.txt"
#define SAVE ROOT "/fixture.bin"
#define TEMP ROOT "/fixture.tmp"

static int mark(const char *s) {
    FILE *f = fopen(REPORT, "a");
    if (!f) return 0;
    int ok = fputs(s, f) >= 0 && fputc('\n', f) != EOF;
    return fclose(f) == 0 && ok;
}
static const uint8_t fixture[] = {0x53,0x56,0x31,0x00,0x01,0x00,0x00,0x00,0x42,0x7f,0x80,0xff};
static int load_fixture(void) {
    uint8_t received[sizeof(fixture)];
    FILE *f = fopen(SAVE, "rb");
    if (!f) return 0;
    int ok = fread(received, 1, sizeof(received), f) == sizeof(received)
        && fgetc(f) == EOF && !ferror(f) && memcmp(received, fixture, sizeof(fixture)) == 0;
    return fclose(f) == 0 && ok ? 1 : -1;
}
static void test_save(void) {
    int old = load_fixture();
    if (old == 1) { mark("save-restored"); return; }
    if (old < 0) { mark("save-corrupt"); return; }
    FILE *f = fopen(TEMP, "wb");
    if (!f) { mark("save-open-failed"); return; }
    int ok = fwrite(fixture, 1, sizeof(fixture), f) == sizeof(fixture);
    if (fclose(f) != 0) ok = 0;
    if (!ok || rename(TEMP, SAVE) != 0 || load_fixture() != 1) {
        mark("save-write-failed");
        return;
    }
    mark("save-created");
}
static void test_audio(void) {
    Result rc = ndspInit();
    if (R_FAILED(rc)) {
        char line[64];
        snprintf(line,sizeof(line),"audio-init-failed=%08lx",(unsigned long)rc);
        mark(line); return;
    }
    const unsigned n = 2205;
    int16_t *pcm = linearAlloc(n * sizeof(*pcm));
    if (!pcm) { mark("audio-allocation-failed"); ndspExit(); return; }
    /* Short low-amplitude synthetic tone, no imported sound data. */
    for (unsigned i = 0; i < n; ++i) pcm[i] = (i % 50 < 25) ? 2000 : -2000;
    DSP_FlushDataCache(pcm, n * sizeof(*pcm));
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    ndspChnReset(0);
    ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
    ndspChnSetRate(0, 22050.0f);
    ndspChnSetFormat(0, NDSP_FORMAT_MONO_PCM16);
    float mix[12] = {0.5f, 0.5f};
    ndspChnSetMix(0, mix);
    ndspWaveBuf wave = {0};
    wave.data_vaddr = pcm;
    wave.nsamples = n;
    ndspChnWaveBufAdd(0, &wave);
    mark("audio-queued");
    for (unsigned i = 0; i < 180 && aptMainLoop(); ++i) {
        if (wave.status == NDSP_WBUF_DONE) break;
        gspWaitForVBlank();
    }
    mark(wave.status == NDSP_WBUF_DONE ? "audio-buffer-completed" : "audio-buffer-timeout");
    ndspChnWaveBufClear(0);
    ndspExit();
    linearFree(pcm);
}
int main(void) {
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, NULL);
    mkdir("sdmc:/3ds", 0777);
    mkdir(ROOT, 0777);
    remove(REPORT);
    mark("startup");
    test_save();
    test_audio();
    mark("input-ready");
    puts("Native service self-test. Press A and Circle Pad up.");
    int button = 0, axis = 0;
    while (aptMainLoop()) {
        hidScanInput();
        u32 held = hidKeysHeld();
        circlePosition pos;
        hidCircleRead(&pos);
        if (!button && (held & KEY_A)) { button = 1; mark("input-a"); }
        if (!axis && pos.dy > 20) { axis = 1; mark("input-circle-up"); }
        if (button && axis) { mark("input-complete"); break; }
        if (held & KEY_START) break;
        gspWaitForVBlank();
    }
    puts("Input stage ended.");
    while (aptMainLoop()) { hidScanInput(); if (hidKeysDown() & KEY_START) break; gspWaitForVBlank(); }
    gfxExit();
    return 0;
}
