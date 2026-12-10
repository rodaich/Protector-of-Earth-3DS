// Synthetic GE register decode plus actual PICA texture environment color.
#include <3ds.h>
#include <citro3d.h>
#include <cstdio>
#include <sys/stat.h>
#include "poe_ge_citro3d.h"
#include "psp_ge_hle_renderer.hpp"
#define REPORT "sdmc:/3ds/ge-env/report.txt"
#define TRANSFER (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
static void mark(const char*s){FILE*f=fopen(REPORT,"a");if(f){fprintf(f,"%s\n",s);fclose(f);}}
static PoeGePipelineVertex v(float x,float y){
    PoeGePipelineVertex p{};p.transformed.screen[0]=x;p.transformed.screen[1]=y;p.transformed.screen[2]=32000;
    p.color.a=255;p.texcoord.u=4;p.texcoord.v=4;return p;
}
static bool frame(PoeGeC3DRenderer&r,C3D_RenderTarget*t,PoeGeState&s){
    uint8_t tex[8*8*4];for(auto&b:tex)b=255;
    if(!poe_ge_c3d_begin_frame(&r,t))return false;
    C3D_RenderTargetClear(t,C3D_CLEAR_ALL,0x000000FF,0);
    if(!poe_ge_c3d_bind_psp_texture(&r,tex,8,8,1,&s,240,400,0))return false;
    auto a=v(0,0),b=v(480,0),c=v(0,272),d=v(480,272);
    poe_ge_c3d_emit_triangle(&r,&a,&b,&c);poe_ge_c3d_emit_triangle(&r,&c,&b,&d);
    return poe_ge_c3d_end_frame(&r);
}
int main(){
    gfxInitDefault();consoleInit(GFX_BOTTOM,nullptr);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/ge-env",0777);remove(REPORT);
    PoeGeState local;poe_ge_state_reset(&local);
    poe_ge_state_command(&local,nullptr,0xCA,0x00332211);
    poe_ge_state_command(&local,nullptr,0xC8,0x00FF00FF);
    if(!local.has_texture_env_color||local.texture_env_color!=0x00332211){mark("failed-direct-decode");return 1;}
    p3p3ds::ge::GeRegisters regs{};
    regs.reg[0xC8]=0x00FF00FF;regs.reg[0xCA]=0x00332211;regs.reg[0xC9]=2;
    regs.reg[0x12]=0x800000;regs.reg[0xD5]=479|(271<<10);
    PoeGeState s;ben10::decode_psp_ge_hle_state(regs,s);
    if(!s.has_texture_env_color||s.texture_env_color!=0x00332211){mark("failed-hle-decode");return 1;}
    if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)){mark("failed-init");return 1;}
    C3D_RenderTarget*t=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    static PoeGeC3DRenderer r;
    if(!t||!poe_ge_c3d_init(&r,256)){mark("failed-renderer");return 1;}
    C3D_RenderTargetSetOutput(t,GFX_TOP,GFX_LEFT,TRANSFER);
    unsigned frames=0;
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        if(!frame(r,t,s)){mark("failed-frame");break;}
        if(++frames==60){mark("PASS environment register");mark("all-pass");}
    }
    poe_ge_c3d_destroy(&r);C3D_RenderTargetDelete(t);C3D_Fini();gfxExit();return 0;
}
