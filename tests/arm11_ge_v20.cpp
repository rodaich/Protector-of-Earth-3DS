// Synthetic regression only: no commercial game data.
#include <3ds.h>
#include <citro3d.h>
#include <cstdio>
#include <memory>
#include <sys/stat.h>
#include "psp_ge_c3d_startup.hpp"
#include "psprecomp/runtime.hpp"
#include "psp_ge_texture_v20.hpp"
#define REPORT "sdmc:/3ds/ge-v20/report.txt"
static void mark(const char *s) {
    std::printf("%s\n",s);
    if(auto *f=std::fopen(REPORT,"a")) {std::fprintf(f,"%s\n",s);std::fclose(f);}
}
static PoeGePipelineVertex v(float x,float y) {
    PoeGePipelineVertex p{};p.transformed.screen[0]=x;p.transformed.screen[1]=y;
    p.transformed.screen[2]=32000;p.color.r=255;p.color.g=255;p.color.b=255;p.color.a=255;return p;
}
int main(){
    gfxInitDefault();consoleInit(GFX_BOTTOM,nullptr);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/ge-v20",0777);std::remove(REPORT);
    if(!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)){mark("FAIL init");return 1;}
    auto *target=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    static PoeGeC3DRenderer r;
    if(!target||!poe_ge_c3d_init(&r,256)){mark("FAIL renderer");return 1;}
    C3D_RenderTargetSetOutput(target,GFX_TOP,GFX_LEFT,
        GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|
        GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));
    auto rt=std::make_unique<psprecomp::Runtime>();
    ben10::PspGeC3DStartupContext c;c.renderer=&r;c.target_width=240;c.target_height=400;c.depth_test=0;
    PoeGeState s;poe_ge_state_reset(&s);s.viewport_valid=1;s.has_texture_function=1;s.texture_function=3;
    s.has_vertex_type=1;s.vertex_type=0x800000;
    p3p3ds::ge::GeRegisters regs{};
    auto owner=std::make_shared<const std::vector<uint8_t>>(256,255);
    ben10::PspGeHleTextureView tex{owner->data(),256,8,8,1,true,false,owner};
    auto state=[&](){ben10::psp_ge_c3d_hle_state_callback(&c,rt->memory(),regs,s,tex);};
    auto triangle=[&](){auto a=v(0,0),b=v(480,0),d=v(0,272);ben10::psp_ge_c3d_triangle_sink(&c,&a,&b,&d);};
    for(unsigned i=0;i<32;++i) state();
    if(c.queued_gpu_texture_bytes!=0){mark("FAIL empty batch charged");return 1;}
    mark("PASS empty batches consume no texture budget");
    triangle();state();triangle();
    if(c.queued_gpu_texture_bytes!=256||c.queued_gpu_texture_owners.size()!=1){mark("FAIL shared budget");return 1;}
    mark("PASS shared immutable texture charged once");
    if(!poe_ge_c3d_begin_frame(&r,target)){mark("FAIL begin");return 1;}
    C3D_RenderTargetClear(target,C3D_CLEAR_ALL,0x000000FF,0);
    ben10::psp_ge_c3d_present_prepared_batches(c);
    if(!poe_ge_c3d_end_frame(&r)||c.batches_presented!=2){mark("FAIL submit");return 1;}
    mark("PASS PICA200 submitted two batches");
    // Force unsupported texture: no partial GPU frame survives.
    ben10::PspGeHleTextureView bad{};bad.native_unavailable=true;
    ben10::psp_ge_c3d_hle_state_callback(&c,rt->memory(),regs,s,bad);
    if(!c.software_scanout_pending||c.queued_gpu_texture_bytes||!c.queued_gpu_texture_owners.empty()){
        mark("FAIL fallback cleanup");return 1;
    }
    mark("PASS fallback drops preparation and releases texture ownership");
    mark("ALL-PASS V20");
    while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
    poe_ge_c3d_destroy(&r);C3D_RenderTargetDelete(target);C3D_Fini();gfxExit();return 0;
}
