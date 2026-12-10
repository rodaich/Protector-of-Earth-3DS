#include "psp_scanout.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef __3DS__
#include <3ds.h>
#include <sys/stat.h>
#endif
enum { STRIDE=512, H=272, N=STRIDE*H*4, OUT=400*240*3 };
static uint8_t source[N], output[OUT+2];
static const unsigned colors[4][4] = {
    {0x001f,0x07e0,0xf800,0xffff},
    {0x801f,0x83e0,0xfc00,0xffff},
    {0xf00f,0xf0f0,0xff00,0xffff},
    {0xff0000ff,0xff00ff00,0xffff0000,0xffffffff}
};
static void make_pattern(unsigned format) {
    unsigned bpp = format==3?4:2;
    memset(source,0x55,sizeof source); /* Padding must not leak into the visible area. */
    for(unsigned y=0;y<H;y++) for(unsigned x=0;x<480;x++) {
        unsigned v=colors[format][(y>=136)*2+(x>=240)];
        for(unsigned k=0;k<bpp;k++) source[(y*STRIDE+x)*bpp+k]=(uint8_t)(v>>(8*k));
    }
}
static void check(unsigned x,unsigned y,unsigned r,unsigned g,unsigned b) {
    const uint8_t *q=output+1+(x*240+239-y)*3;
    assert(q[0]==b && q[1]==g && q[2]==r);
}
static void test(unsigned fmt) {
    unsigned bytes=STRIDE*H*(fmt==3?4:2);
    make_pattern(fmt);
    memset(output,0xa5,sizeof output);
    assert(!psp_scanout(source,bytes-1,STRIDE,fmt,output+1,OUT));
    assert(!psp_scanout(source,bytes,STRIDE,fmt,output+1,OUT-1));
    assert(!psp_scanout(source,bytes,480,fmt,output+1,OUT));
    assert(!psp_scanout(source,bytes,STRIDE,4,output+1,OUT));
    for(unsigned i=0;i<sizeof output;i++) assert(output[i]==0xa5);
    assert(psp_scanout(source,bytes,STRIDE,fmt,output+1,OUT));
    assert(output[0]==0xa5 && output[OUT+1]==0xa5);
    check(0,0,0,0,0); check(399,239,0,0,0);
    check(0,6,255,0,0); check(399,6,0,255,0);
    check(0,232,0,0,255); check(399,232,255,255,255);
    check(199,100,255,0,0); check(200,100,0,255,0);
}
int main(void) {
#ifdef __3DS__
    gfxInitDefault();
    gfxSetDoubleBuffering(GFX_TOP,false);
    consoleInit(GFX_BOTTOM,NULL);
    mkdir("sdmc:/3ds",0777);
    mkdir("sdmc:/3ds/arm11-framebuffer-scanout",0777);
    FILE *report=fopen("sdmc:/3ds/arm11-framebuffer-scanout/report.txt","w");
    assert(report);
#endif
    for(unsigned fmt=0;fmt<4;fmt++) {
        test(fmt);
        printf("PASS format=%u\n",fmt);
#ifdef __3DS__
        fprintf(report,"PASS format=%u\n",fmt); fflush(report);
#endif
    }
#ifdef __3DS__
    unsigned frames=0;
    while(aptMainLoop()) {
        hidScanInput();
        if(hidKeysDown()&KEY_START) break;
        uint16_t w,h;
        uint8_t *fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&w,&h);
        assert(w==240 && h==400);
        memcpy(fb,output+1,OUT);
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
        if(++frames==120) {
            fprintf(report,"PASS frames=120\n"); fflush(report);
            puts("PASS frames=120");
        }
    }
    fclose(report);
    gfxExit();
#endif
    return 0;
}
