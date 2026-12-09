/* Synthetic ARM11 regression runner: no commercial game files required. */
#include <3ds.h>
#include <citro3d.h>
#include <stdio.h>
#include <sys/stat.h>

#define REPORT "sdmc:/3ds/arm11-ge-selftest/report.txt"
#define TRANSFER (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | \
    GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | \
    GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) | GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))

int ge_exec_test(void);
int ge_pipeline_test(void);
int ge_texture_test(void);
int ge_morph_test(void);
int ge_transform_test(void);

static int report(const char *stage, const char *detail) {
    FILE *f = fopen(REPORT, "a");
    if (!f) return 0;
    int written = fprintf(f, "stage=%s detail=%s\n", stage, detail);
    return fclose(f) == 0 && written > 0;
}

int main(void) {
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, NULL);
    mkdir("sdmc:/3ds", 0777);
    mkdir("sdmc:/3ds/arm11-ge-selftest", 0777);
    remove(REPORT);
    if (!report("startup", "ARM11")) goto finish;
    const struct { const char *name; int (*run)(void); } tests[] = {
        {"ge-exec", ge_exec_test}, {"ge-pipeline", ge_pipeline_test},
        {"ge-texture", ge_texture_test}, {"ge-morph", ge_morph_test},
        {"ge-transform", ge_transform_test},
    };
    for (unsigned i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        report("running", tests[i].name);
        if (tests[i].run() != 0) {
            report("failed", tests[i].name);
            goto finish;
        }
        if (!report("passed", tests[i].name)) goto finish;
    }
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
        report("failed", "C3D_Init");
        goto finish;
    }
    C3D_RenderTarget *target = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    if (!target) {
        report("failed", "render-target");
        C3D_Fini();
        goto finish;
    }
    C3D_RenderTargetSetOutput(target, GFX_TOP, GFX_LEFT, TRANSFER);
    report("gpu-ready", "PICA200");
    unsigned frames = 0;
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) continue;
        C3D_RenderTargetClear(target, C3D_CLEAR_ALL, 0x16B85AFF, 0);
        C3D_FrameDrawOn(target);
        C3D_FrameEnd(0);
        if (++frames == 120) {
            report("frames-presented", "120");
            puts("ARM11 GE tests passed. GPU frame test active.");
        }
    }
    C3D_RenderTargetDelete(target);
    C3D_Fini();
finish:
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        gspWaitForVBlank();
    }
    gfxExit();
    return 0;
}
