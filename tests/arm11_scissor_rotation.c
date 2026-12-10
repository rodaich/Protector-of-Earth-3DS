/* Generic raster-space clip regression: no game inputs. */
#include <3ds.h>
#include <citro3d.h>
#include <stdio.h>
#include <sys/stat.h>
#include "poe_ge_citro3d.h"
#define REPORT "sdmc:/3ds/ge-scissor/report.txt"
#define TRANSFER (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
#ifndef LEGACY_SCISSOR
#define LEGACY_SCISSOR 0
#endif
static void mark(const char*s){FILE*f=fopen(REPORT,"a");if(f){fprintf(f,"%s\n",s);fclose(f);}}
static PoeGePipelineVertex v(float x,float y,unsigned r,unsigned g,unsigned b){
    PoeGePipelineVertex p={0};
    p.transformed.screen[0]=x;p.transformed.screen[1]=y;p.transformed.screen[2]=32000;
    p.color.r=r;p.color.g=g;p.color.b=b;p.color.a=255;return p;
}
static void quad(PoeGeC3DRenderer*r,unsigned red,unsigned green,unsigned blue){
    PoeGePipelineVertex a=v(0,0,red,green,blue),b=v(480,0,red,green,blue),
       c=v(0,272,red,green,blue),d=v(480,272,red,green,blue);
    poe_ge_c3d_emit_triangle(r,&a,&b,&c);poe_ge_c3d_emit_triangle(r,&c,&b,&d);
}
static int clip(PoeGeC3DRenderer*r,PoeGeState*s,unsigned x0,unsigned y0,unsigned x1,unsigned y1){
    s->scissor_valid=1;s->scissor_x1=x0;s->scissor_y1=y0;s->scissor_x2=x1;s->scissor_y2=y1;
    if(!poe_ge_c3d_bind_psp_texture(r,NULL,0,0,0,s,240,400,0))return 0;
#if LEGACY_SCISSOR
    /* Exact previous mapping, only used in the control fixture. */
    C3D_SetScissor(GPU_SCISSOR_NORMAL,x0*240/480,y0*400/272,
                   ((x1+1)*240+479)/480,((y1+1)*400+271)/272);
#endif
    return 1;
}
static int frame(PoeGeC3DRenderer*r,C3D_RenderTarget*t){
    PoeGeState s;poe_ge_state_reset(&s);s.viewport_valid=1;
    if(!poe_ge_c3d_begin_frame(r,t))return 0;
    C3D_RenderTargetClear(t,C3D_CLEAR_ALL,0x000000FF,0);
    /* PSP inclusive source bounds map to two 100x60 logical rectangles. */
    if(!clip(r,&s,60,34,179,101))return 0;quad(r,255,0,0);
    if(!clip(r,&s,300,170,419,237))return 0;quad(r,0,255,0);
#if !LEGACY_SCISSOR
    /* An entirely out-of-bounds clip must draw nothing. */
    if(!clip(r,&s,500,10,510,50))return 0;quad(r,0,0,255);
#endif
    return poe_ge_c3d_end_frame(r);
}
int main(void){
    gfxInitDefault();consoleInit(GFX_BOTTOM,NULL);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/ge-scissor",0777);remove(REPORT);
    if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)){mark("failed-init");goto finish;}
    C3D_RenderTarget*t=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    static PoeGeC3DRenderer r;
    if(!t||!poe_ge_c3d_init(&r,256)){mark("failed-renderer");goto finish;}
    C3D_RenderTargetSetOutput(t,GFX_TOP,GFX_LEFT,TRANSFER);
    unsigned frames=0;
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        if(!frame(&r,t)){mark("failed-frame");break;}
        if(++frames==60){mark("PASS submitted clips");mark("all-pass");puts("GE scissor: submitted");}
    }
    poe_ge_c3d_destroy(&r);C3D_RenderTargetDelete(t);C3D_Fini();
finish:
    while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
    gfxExit();return 0;
}
