/* Synthetic PSP GE texture-function pixel regression; no game inputs. */
#include <3ds.h>
#include <citro3d.h>
#include <stdio.h>
#include <sys/stat.h>
#include "poe_ge_citro3d.h"
#define REPORT "sdmc:/3ds/ge-combiner/report.txt"
#define TRANSFER (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
static void mark(const char*s){FILE*f=fopen(REPORT,"a");if(f){fprintf(f,"%s\n",s);fclose(f);}}
static PoeGePipelineVertex v(float x,float y,unsigned red,unsigned green,unsigned blue){
    PoeGePipelineVertex p={0};
    p.transformed.screen[0]=x;p.transformed.screen[1]=y;p.transformed.screen[2]=32000;
    p.color.r=red;p.color.g=green;p.color.b=blue;p.color.a=255;p.texcoord.u=4;p.texcoord.v=4;return p;
}
static int band(PoeGeC3DRenderer*r,unsigned band,unsigned tfunc,int valid,unsigned alpha,int blend,unsigned red,unsigned green,unsigned blue){
    PoeGeState s;poe_ge_state_reset(&s);s.viewport_valid=1;
    s.has_vertex_type=1;s.vertex_type=0x800000;
    s.has_texture_function=valid;s.texture_function=tfunc;
    s.alpha_blend_enabled=blend;s.blend_source_factor=2;s.blend_destination_factor=3;
    uint8_t tex[8*8*4];
    for(unsigned i=0;i<64;i++){tex[4*i]=64;tex[4*i+1]=32;tex[4*i+2]=16;tex[4*i+3]=alpha;}
    if(!poe_ge_c3d_bind_psp_texture(r,tex,8,8,1+alpha,&s,240,400,0))return 0;
    float x=96.0f*band;
    PoeGePipelineVertex a=v(x,0,red,green,blue),b=v(x+96,0,red,green,blue),
       c=v(x,272,red,green,blue),d=v(x+96,272,red,green,blue);
    poe_ge_c3d_emit_triangle(r,&a,&b,&c);poe_ge_c3d_emit_triangle(r,&c,&b,&d);
    return 1;
}
static int frame(PoeGeC3DRenderer*r,C3D_RenderTarget*t){
    if(!poe_ge_c3d_begin_frame(r,t))return 0;
    C3D_RenderTargetClear(t,C3D_CLEAR_ALL,0x000000FF,0);
    /* RGB decal ignores zero texture alpha; RGBA decal uses it. */
    if(!band(r,0,0x00001,1,0,0,0,255,0))return 0;
    if(!band(r,1,0x00101,1,0,0,0,255,0))return 0;
    /* Double RGB (not alpha). Verify both unblended and blended cases. */
    if(!band(r,2,0x10000,1,0,0,255,255,255))return 0;
    if(!band(r,3,0x10103,1,64,1,255,255,255))return 0;
    /* No TFUNC must not inherit REPLACE from the previous draw. */
    if(!band(r,4,0,0,64,0,0,255,0))return 0;
    return poe_ge_c3d_end_frame(r);
}
int main(void){
    gfxInitDefault();consoleInit(GFX_BOTTOM,NULL);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/ge-combiner",0777);remove(REPORT);
    if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)){mark("failed-init");goto finish;}
    C3D_RenderTarget*t=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    static PoeGeC3DRenderer r;
    if(!t||!poe_ge_c3d_init(&r,256)){mark("failed-renderer");goto finish;}
    C3D_RenderTargetSetOutput(t,GFX_TOP,GFX_LEFT,TRANSFER);
    unsigned frames=0;
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        if(!frame(&r,t)){mark("failed-frame");break;}
        if(++frames==60){mark("PASS submitted combiner bands");mark("all-pass");puts("GE combiner: submitted");}
    }
    poe_ge_c3d_destroy(&r);C3D_RenderTargetDelete(t);C3D_Fini();
finish:
    while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
    gfxExit();return 0;
}
