#include <3ds.h>
#include <cstdio>
#include <sys/stat.h>
int memory_regression();
static void report(const char *s) {
    if (auto *file = std::fopen("sdmc:/3ds/memory-alias-test/report.txt","a")) {
        std::fprintf(file,"%s\n",s); std::fclose(file);
    }
}
int main() {
    gfxInitDefault();
    consoleInit(GFX_BOTTOM,nullptr);
    mkdir("sdmc:/3ds",0777);
    mkdir("sdmc:/3ds/memory-alias-test",0777);
    std::remove("sdmc:/3ds/memory-alias-test/report.txt");
    report("startup");
    int rc = memory_regression();
    report(rc == 0 ? "memory-alias-regression-pass" : "memory-alias-regression-fail");
    std::puts(rc == 0 ? "PSP memory aliases: PASS" : "PSP memory aliases: FAIL");
    while (aptMainLoop()) { hidScanInput(); if (hidKeysDown() & KEY_START) break; gspWaitForVBlank(); }
    gfxExit();
    return rc;
}
