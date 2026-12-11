// Generic ARM11 presentation regression; no game executable or assets.
#include <3ds.h>
#include <citro3d.h>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <sys/stat.h>
#include "psp_display_presenter.hpp"
#include "psp_ge_c3d_startup.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "psprecomp/runtime.hpp"
#define DIR "sdmc:/3ds/display-presenter/"
#define REPORT DIR "report.txt"
#define TRANSFER (GX_TRANSFER_FLIP_VERT(0)|GX_TRANSFER_OUT_TILED(0)|GX_TRANSFER_RAW_COPY(0)|GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8)|GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
static void require(bool b,const char*why){if(!b)throw std::runtime_error(why);}
static void mark(const char*s){auto*f=fopen(REPORT,"a");if(f){fprintf(f,"%s\n",s);fclose(f);}puts(s);}
static bool ready(unsigned n){char path[128];snprintf(path,sizeof path,DIR "advance%u",n);auto*f=fopen(path,"r");if(!f)return false;fclose(f);return true;}
static void phase(const char*label,unsigned n){
    for(unsigned i=0;i<30&&aptMainLoop();++i)gspWaitForVBlank();
    mark(label);
    while(aptMainLoop()&&!ready(n))gspWaitForVBlank();
}
static PoeGePipelineVertex v(float x,float y){
    PoeGePipelineVertex p{};p.transformed.screen[0]=x;p.transformed.screen[1]=y;p.transformed.screen[2]=32000;
    p.color.b=255;p.color.a=255;return p;
}
static void run(){
    require(C3D_Init(C3D_DEFAULT_CMDBUF_SIZE),"C3D init");
    auto*t=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
    static PoeGeC3DRenderer r;require(t&&poe_ge_c3d_init(&r,256),"renderer init");
    C3D_RenderTargetSetOutput(t,GFX_TOP,GFX_LEFT,TRANSFER);
    auto rt=std::make_unique<psprecomp::Runtime>();
    auto kernel=std::make_unique<p3p3ds::KernelState>();
    auto&mem=rt->memory();
    p3p3ds::hle::register_display_module(*rt,*kernel);
    auto call=[&](uint32_t nid,uint32_t a=0,uint32_t b=0,uint32_t c=0,uint32_t d=0){
        psprecomp::AllegrexContext ctx{};ctx.gpr[4]=a;ctx.gpr[5]=b;ctx.gpr[6]=c;ctx.gpr[7]=d;
        rt->invoke_import("sceDisplay",nid,ctx);require(ctx.gpr[2]==0,"display import failed");
    };
    constexpr uint32_t A=0x04000000u,span=512u*272u*4u;
    auto fill=[&](uint32_t addr,uint32_t rgba){for(uint32_t i=0;i<span;i+=4)mem.store32(addr+i,rgba);};
    fill(A,0xff0000ffu);fill(A+span,0xff00ff00u);
    call(0x0e20f177,0,480,272);
    call(0x289d82fe,A,512,3,0);
    ben10::PspGeC3DStartupContext c;c.renderer=&r;c.target_width=240;c.target_height=400;c.depth_test=0;
    ben10::PspDisplayPresenter presenter;
    using Result=ben10::PspPresentationResult;
    auto latest=Result::retry;
    auto &display=kernel->display();
    display.on_vblank=[&](const p3p3ds::hle::DisplayFramebufInfo &info){
        latest=presenter.present(c,t,mem,info,0x000000FFu);
    };
    auto queue_blue=[&]{
        PoeGeState s;poe_ge_state_reset(&s);s.viewport_valid=1;s.has_vertex_type=1;s.vertex_type=0x800000;
        p3p3ds::ge::GeRegisters regs{};ben10::PspGeHleTextureView none{};
        ben10::psp_ge_c3d_hle_state_callback(&c,mem,regs,s,none);
        auto a=v(0,0),b=v(480,0),d=v(480,272),e=v(0,272);
        ben10::psp_ge_c3d_triangle_sink(&c,&a,&b,&e);
        ben10::psp_ge_c3d_triangle_sink(&c,&e,&b,&d);
    };
    // Exactly the startup transition: a diagnostic frame has ended and no
    // Citro3D frame is open when the first guest geometry arrives.
    require(poe_ge_c3d_begin_frame(&r,t),"diagnostic begin");
    C3D_RenderTargetClear(t,C3D_CLEAR_ALL,0x000000FFu,0);
    poe_ge_c3d_draw_diagnostic_triangle(&r);
    require(poe_ge_c3d_end_frame(&r),"diagnostic end");
    queue_blue();display.advance_vblank();
    require(latest==Result::gpu && presenter.gpu_frames==1 && r.pica_vertices_submitted>=6,"first guest GE frame");
    mark("PASS first queued GE frame after closed diagnostic");
    phase("phase=blue-first",1);
    display.advance_vblank();
    require(latest==Result::scanout && presenter.scanout_frames==1,"CPU framebuffer");
    mark("PASS framebuffer-only vblank scanout");phase("phase=red-cpu",2);
    auto bad=display.framebuf(0);bad.topaddr=0x40000000u;
    require(presenter.present(c,t,mem,bad,0)==Result::preserved,"malformed framebuffer");
    mark("PASS invalid framebuffer preserves visible image");phase("phase=red-preserved",3);
    call(0x289d82fe,(A+span)|0x40000000u,512,3,1);
    display.advance_vblank();
    require(latest==Result::scanout && presenter.scanout_frames==2,"pending framebuffer");
    mark("PASS vblank commits aliased pending buffer");phase("phase=green-cpu",4);
    queue_blue();display.advance_vblank();
    require(latest==Result::gpu && presenter.gpu_frames==2 && !presenter.begin_failures && !presenter.empty_gpu_frames,"GPU return");
    mark("PASS GPU resumes after software scanout");phase("phase=blue-return",5);
    mark("all-pass");
    display.on_vblank={};
    C3D_FrameSync();poe_ge_c3d_destroy(&r);C3D_RenderTargetDelete(t);C3D_Fini();
}
int main(){
    gfxInitDefault();gfxSetDoubleBuffering(GFX_TOP,true);consoleInit(GFX_BOTTOM,nullptr);
    mkdir("sdmc:/3ds",0777);mkdir(DIR,0777);remove(REPORT);
    try{run();}catch(const std::exception&e){mark(e.what());mark("failed");}
    while(aptMainLoop())gspWaitForVBlank();
    gfxExit();return 0;
}
