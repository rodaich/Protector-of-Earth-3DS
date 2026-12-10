// Generic PSP GE prepared-batch state isolation; no game content.
#include <3ds.h>
#include <citro3d.h>
#include <cstdio>
#include <memory>
#include <sys/stat.h>
#include "psp_ge_c3d_startup.hpp"
#include "p3p3ds/ge/renderer.hpp"
#include "psprecomp/runtime.hpp"
#define REPORT "sdmc:/3ds/ge-batch/report.txt"
#define TRANSFER (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
static void mark(const char*s){FILE*f=fopen(REPORT,"a");if(f){fprintf(f,"%s\n",s);fclose(f);}}
static PoeGePipelineVertex v(float x,float y,unsigned red,unsigned green,unsigned blue){
    PoeGePipelineVertex p{};p.transformed.screen[0]=x;p.transformed.screen[1]=y;p.transformed.screen[2]=32000;
    p.color.r=red;p.color.g=green;p.color.b=blue;p.color.a=255;p.texcoord.u=4;p.texcoord.v=4;return p;
}
static void quad(ben10::PspGeC3DStartupContext&c,float x,unsigned red,unsigned green,unsigned blue){
    auto a=v(x,0,red,green,blue),b=v(x+160,0,red,green,blue),d=v(x+160,272,red,green,blue),e=v(x,272,red,green,blue);
    ben10::psp_ge_c3d_triangle_sink(&c,&a,&b,&e);ben10::psp_ge_c3d_triangle_sink(&c,&e,&b,&d);
}
static bool frame(ben10::PspGeC3DStartupContext&c,C3D_RenderTarget*t,psprecomp::GuestMemory&mem){
    PoeGeState s;poe_ge_state_reset(&s);s.viewport_valid=1;s.has_texture_function=1;s.texture_function=3;
    s.has_vertex_type=1;s.vertex_type=0x800000;
    p3p3ds::ge::GeRegisters regs{};
    uint8_t rgba[8*8*4];for(unsigned i=0;i<64;i++){rgba[i*4]=255;rgba[i*4+1]=0;rgba[i*4+2]=0;rgba[i*4+3]=255;}
    ben10::PspGeHleTextureView red{rgba,sizeof rgba,8,8,1,true},none{};
    if(!poe_ge_c3d_begin_frame(c.renderer,t))return false;
    C3D_RenderTargetClear(t,C3D_CLEAR_ALL,0x000000FF,0);
    auto state=[&](const ben10::PspGeHleTextureView&tex){ben10::psp_ge_c3d_hle_state_callback(&c,mem,regs,s,tex);};
    state(red); // fully clipped primitive: no vertices
    state(none);quad(c,0,0,255,0);
    state(red);quad(c,160,0,0,255);
    state(none); // second empty primitive, then a visible untextured draw
    state(none);quad(c,320,255,255,0);
    ben10::psp_ge_c3d_present_prepared_batches(c);
    return poe_ge_c3d_end_frame(c.renderer);
}
int main(){
    gfxInitDefault();consoleInit(GFX_BOTTOM,nullptr);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/ge-batch",0777);remove(REPORT);
    if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)){mark("failed-init");return 1;}
    C3D_RenderTarget*t=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    static PoeGeC3DRenderer r;
    if(!t||!poe_ge_c3d_init(&r,256)){mark("failed-renderer");return 1;}
    C3D_RenderTargetSetOutput(t,GFX_TOP,GFX_LEFT,TRANSFER);
    auto rt=std::make_unique<psprecomp::Runtime>();
    ben10::PspGeC3DStartupContext c;c.renderer=&r;c.target_width=240;c.target_height=400;c.depth_test=0;
    unsigned frames=0;
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        if(!frame(c,t,rt->memory())){mark("failed-frame");break;}
        if(++frames==60){
            if(c.batches_presented!=180||c.batch_sequence_gaps){mark("failed-sequence");break;}
            mark("PASS submitted batch sequence");mark("all-pass");
        }
    }
    poe_ge_c3d_destroy(&r);C3D_RenderTargetDelete(t);C3D_Fini();gfxExit();return 0;
}
