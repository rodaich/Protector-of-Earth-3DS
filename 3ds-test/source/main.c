#include <3ds.h>
#include <stdio.h>
#include <stdbool.h>

static int clampi(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

int main(void) {
    gfxInitDefault();
    PrintConsole *top = consoleInit(GFX_TOP, NULL);
    PrintConsole bottom;
    consoleInit(GFX_BOTTOM, &bottom);

    int px = 25, py = 14;
    int palette = 0;
    const char *forms[] = { "HUMAN", "HEATBLAST", "FOUR ARMS" };
    bool touched = false;

    while (aptMainLoop()) {
        hidScanInput();
        u32 down = hidKeysDown();
        u32 held = hidKeysHeld();

        circlePosition circle;
        hidCircleRead(&circle);

        if (held & KEY_LEFT)  --px;
        if (held & KEY_RIGHT) ++px;
        if (held & KEY_UP)    --py;
        if (held & KEY_DOWN)  ++py;
        if (circle.dx > 900) ++px;
        if (circle.dx < -900) --px;
        if (circle.dy > 900) --py;
        if (circle.dy < -900) ++py;

        if (down & KEY_A) palette = 1;
        if (down & KEY_B) palette = 0;
        if (down & KEY_X) palette = 2;
        if (down & KEY_START) break;

        touchPosition touch;
        hidTouchRead(&touch);
        touched = (held & KEY_TOUCH) != 0;
        if (touched) {
            px = clampi((int)touch.px * 50 / 320, 1, 46);
            py = clampi((int)touch.py * 30 / 240, 2, 26);
        }

        px = clampi(px, 1, 46);
        py = clampi(py, 2, 26);

        consoleSelect(top);
        consoleClear();
        printf("PROTECTOR OF EARTH | 3DS NATIVE TEST\n");
        printf("===============================================\n");
        printf("          .----------------------------.\n");
        printf("          |       TEST ARENA            |\n");
        printf("          |                              |\n");
        for (int row = 3; row < 27; ++row) {
            if (row == py) {
                printf("          |");
                for (int col = 1; col < px; ++col) putchar(' ');
                printf("%s", palette == 1 ? "[HEAT]" : (palette == 2 ? "[4ARM]" : "[DINO]"));
                for (int col = px + 5; col < 36; ++col) putchar(' ');
                printf("|\n");
            } else {
                printf("          |                              |\n");
            }
        }
        printf("          '------------------------------'\n");
        printf("\n");
        printf("Native libctru harness. No PSP code is running.\n");

        consoleSelect(&bottom);
        consoleClear();
        printf("INPUT / RUNTIME STATUS\n");
        printf("------------------------------\n");
        printf("Form: %s\n", forms[palette]);
        printf("Object position: %d, %d\n", px, py);
        printf("Circle Pad: %d, %d\n", circle.dx, circle.dy);
        printf("Touch: %s", touched ? "ACTIVE" : "idle");
        if (touched) printf(" (%u, %u)", touch.px, touch.py);
        printf("\n\n");
        printf("D-Pad / Circle Pad: move\n");
        printf("Touch screen: teleport\n");
        printf("A: HeatBlast  B: Human\n");
        printf("X: Four Arms\n");
        printf("START: exit\n\n");
        printf("Build target: Nintendo 3DS .3dsx\n");
        printf("Graphics: dual-screen text diagnostics\n");
        printf("Runtime: native ARM11 / libctru\n");

        gspWaitForVBlank();
    }

    gfxExit();
    return 0;
}
