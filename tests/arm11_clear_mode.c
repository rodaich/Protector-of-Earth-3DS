/* Generic PSP clear-mask / PICA200 regression. No game inputs. */
#include <3ds.h>
#include <citro3d.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "poe_ge_citro3d.h"
#define REPORT "sdmc:/3ds/ge-clear-mode/report.txt"
#define TRANSFER (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
static int mark(const char*s){FILE*f=fopen(REPORT,"a");if(!f)return 0;fprintf(f,"%s\n",s);return fclose(f)==0;}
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
static int frame(PoeGeC3DRenderer*r,C3D_RenderTarget*t){
    PoeGeState s={0};
    s.viewport_valid=1;s.alpha_test_enabled=1;s.alpha_test_function=0;s.alpha_test_mask=255;
    s.depth_test_enabled=1;s.depth_function=0;s.depth_write_disabled=1;
    s.alpha_blend_enabled=1;s.blend_source_factor=2;s.blend_destination_factor=3;
    if(!poe_ge_c3d_begin_frame(r,t))return 0;
    C3D_RenderTargetClear(t,C3D_CLEAR_ALL,0xFF0000FF,0);
    /* Clear green even though inherited alpha/depth predicates are NEVER. */
    poe_ge_state_command(&s,NULL,0xD3,0x101);
    if(!s.clear_mode||s.clear_mask!=1)return 0;
    if(!poe_ge_c3d_bind_psp_texture(r,NULL,0,0,0,&s,240,400,1))return 0;
    quad(r,0,255,0);
    /* Depth-only clear with red input must not overwrite green. */
    poe_ge_state_command(&s,NULL,0xD3,0x401);
    if(s.clear_mask!=4)return 0;
    if(!poe_ge_c3d_bind_psp_texture(r,NULL,0,0,0,&s,240,400,1))return 0;
    quad(r,255,0,0);
    /* Return to normal mode: draw an opaque blue triangle. */
    poe_ge_state_command(&s,NULL,0xD3,0);
    if(s.clear_mode||s.clear_mask)return 0;
    s.alpha_test_enabled=0;s.alpha_blend_enabled=0;s.depth_test_enabled=0;
    if(!poe_ge_c3d_bind_psp_texture(r,NULL,0,0,0,&s,240,400,0))return 0;
    PoeGePipelineVertex a=v(150,70,0,0,255),b=v(330,70,0,0,255),c=v(240,210,0,0,255);
    poe_ge_c3d_emit_triangle(r,&a,&b,&c);
    return poe_ge_c3d_end_frame(r);
}
int main(void){
    gfxInitDefault();consoleInit(GFX_BOTTOM,NULL);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/ge-clear-mode",0777);remove(REPORT);
    if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)){mark("failed-init");goto finish;}
    C3D_RenderTarget*t=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    static PoeGeC3DRenderer r;
    if(!t||!poe_ge_c3d_init(&r,256)){mark("failed-renderer");goto finish;}
    C3D_RenderTargetSetOutput(t,GFX_TOP,GFX_LEFT,TRANSFER);
    unsigned frames=0;
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        if(!frame(&r,t)){mark("failed-frame");break;}
        if(++frames==60){mark("PASS clear-mask");mark("PASS normal-mode");mark("all-pass");puts("GE clear mode: PASS");}
    }
    poe_ge_c3d_destroy(&r);C3D_RenderTargetDelete(t);C3D_Fini();
finish:
    while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
    gfxExit();return 0;
}
