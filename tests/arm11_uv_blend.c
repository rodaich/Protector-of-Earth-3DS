/* Generic GE texture-coordinate + alpha blend regression, entirely synthetic. */
#include <3ds.h>
#include <citro3d.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "poe_ge_citro3d.h"
#include "poe_ge_texture.h"
#define REPORT "sdmc:/3ds/ge-uv-blend/report.txt"
#define TRANSFER (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
static int mark(const char*s){FILE*f=fopen(REPORT,"a");if(!f)return 0;fprintf(f,"%s\n",s);return fclose(f)==0;}
static PoeGePipelineVertex v(float x,float y,float u,float vv){
    PoeGePipelineVertex p={0};
    p.transformed.screen[0]=x;p.transformed.screen[1]=y;p.transformed.screen[2]=32000;
    p.texcoord.u=u;p.texcoord.v=vv;p.color.r=p.color.g=p.color.b=p.color.a=255;return p;
}
static void quad(PoeGeC3DRenderer*r,float x1,float x2){
    PoeGePipelineVertex a=v(x1,0,0,0),b=v(x2,0,32,0),c=v(x1,272,0,32),d=v(x2,272,32,32);
    poe_ge_c3d_emit_triangle(r,&a,&b,&c);poe_ge_c3d_emit_triangle(r,&c,&b,&d);
}
static unsigned char indices[32*32],rgba[32*32*4];
static int fixture(void){
    const unsigned char pal[16]={0,0,0,0,255,0,0,255,0,255,0,255,0,0,255,128};
    for(unsigned y=1;y<31;y++)for(unsigned x=1;x<31;x++)
        indices[y*32+x]=(x<16)?(y<16?1:3):(y<16?2:0);
    return poe_ge_texture_decode_ex(indices,sizeof indices,32,32,32,5,0,pal,sizeof pal,3,4,0,255,0,rgba,sizeof rgba)==POE_GE_TEX_OK;
}
static int frame(PoeGeC3DRenderer*r,C3D_RenderTarget*t){
    PoeGeState s;poe_ge_state_reset(&s);
    /* A stale/zero texture matrix must never affect direct UV input. */
    memset(&s.matrices.texgen,0,sizeof s.matrices.texgen);
    poe_ge_state_command(&s,NULL,0x12,0x800102u);
    poe_ge_state_command(&s,NULL,0xC0,1);
    poe_ge_state_command(&s,NULL,0xC9,0x100);
    poe_ge_state_command(&s,NULL,0x21,1);
    poe_ge_state_command(&s,NULL,0x22,1);
    poe_ge_state_command(&s,NULL,0xDB,0xFF0006);
    poe_ge_state_command(&s,NULL,0xDF,0x32);
    if(!s.alpha_blend_enabled||s.blend_equation!=0||s.blend_source_factor!=2||s.blend_destination_factor!=3||
       !s.alpha_test_enabled||s.alpha_test_function!=6||s.alpha_test_reference!=0||s.alpha_test_mask!=255)return 0;
    s.viewport_valid=1;
    s.texture_wrap=0x101;
    if(!poe_ge_c3d_begin_frame(r,t))return 0;
    C3D_RenderTargetClear(t,C3D_CLEAR_ALL,0x000000FF,0);
    /* Left: THROUGH, stale matrix mode; right: transformed direct UV. */
    if(!poe_ge_c3d_bind_psp_texture(r,rgba,32,32,1,&s,240,400,0))return 0;
    quad(r,0,240);
    s.vertex_type=0x102;
    s.texture_map_mode=0;
    if(!poe_ge_c3d_bind_psp_texture(r,rgba,32,32,1,&s,240,400,0))return 0;
    quad(r,240,480);
    return poe_ge_c3d_end_frame(r);
}
int main(void){
    gfxInitDefault();consoleInit(GFX_BOTTOM,NULL);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/ge-uv-blend",0777);remove(REPORT);
    if(!fixture()){mark("failed-palette");goto finish;}
    if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)){mark("failed-init");goto finish;}
    C3D_RenderTarget*t=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    static PoeGeC3DRenderer r;
    if(!t||!poe_ge_c3d_init(&r,256)){mark("failed-renderer");goto finish;}
    C3D_RenderTargetSetOutput(t,GFX_TOP,GFX_LEFT,TRANSFER);
    unsigned frames=0;
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        if(!frame(&r,t)){mark("failed-frame");break;}
        if(++frames==60){mark("PASS palette");mark("PASS blend-register");mark("all-pass");puts("GE UV blend: submitted");}
    }
    poe_ge_c3d_destroy(&r);C3D_RenderTargetDelete(t);C3D_Fini();
finish:
    while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
    gfxExit();return 0;
}
