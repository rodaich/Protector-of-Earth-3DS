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
    auto owner=std::make_shared<const std::vector<uint8_t>>(rgba,rgba+sizeof rgba);
    ben10::PspGeHleTextureView red{owner->data(),sizeof rgba,8,8,1,true,false,owner},none{};
    if(!poe_ge_c3d_begin_frame(c.renderer,t))return false;
    C3D_RenderTargetClear(t,C3D_CLEAR_ALL,0x000000FF,0);
    auto state=[&](const ben10::PspGeHleTextureView&tex){ben10::psp_ge_c3d_hle_state_callback(&c,mem,regs,s,tex);};
    state(red); // fully clipped primitive: no vertices
    state(none);quad(c,0,0,255,0);
    state(red);quad(c,160,0,0,255);
    state(none); // second empty primitive, then a visible untextured draw
    state(none);quad(c,320,255,255,0);
    if(c.ready_batches.size()!=2||c.ready_batches[1].texture_snapshot!=owner||
       !c.ready_batches[1].texture_rgba.empty())return false;
    std::weak_ptr<const std::vector<uint8_t>> retained=owner;
    owner.reset();red.owner.reset();
    if(retained.expired()||c.ready_batches[1].texture_data()[0]!=255)return false;
    ben10::psp_ge_c3d_present_prepared_batches(c);
    if(!retained.expired())return false;
    return poe_ge_c3d_end_frame(c.renderer);
}
static bool cache_frame(PoeGeC3DRenderer&r,C3D_RenderTarget*t,bool first){
    PoeGeState s;poe_ge_state_reset(&s);s.viewport_valid=1;s.has_texture_function=1;
    s.texture_function=3;s.has_vertex_type=1;s.vertex_type=0x800000;
    if(!poe_ge_c3d_begin_frame(&r,t))return false;
    C3D_RenderTargetClear(t,C3D_CLEAR_ALL,0x000000FF,0);
    uint8_t rgba[8*8*4];
    auto draw=[&](uint64_t hash,unsigned red,unsigned green,unsigned blue,unsigned x){
        for(unsigned i=0;i<64;i++){rgba[i*4]=red;rgba[i*4+1]=green;rgba[i*4+2]=blue;rgba[i*4+3]=255;}
        if(!poe_ge_c3d_bind_psp_texture(&r,rgba,8,8,hash,&s,240,400,0))return false;
        auto a=v(x,0,255,255,255),b=v(x+40,0,255,255,255),c=v(x,272,255,255,255),d=v(x+40,272,255,255,255);
        poe_ge_c3d_emit_triangle(&r,&a,&b,&c);
        poe_ge_c3d_emit_triangle(&r,&c,&b,&d);
        return true;
    };
    if(first){
        const auto uploads=r.texture_uploads,hits=r.texture_cache_hits;
        if(!draw(101,255,0,0,0)||!draw(102,0,255,0,40)||!draw(101,255,0,0,80))return false;
        if(r.texture_uploads!=uploads+2||r.texture_cache_hits!=hits+1)return false;
        mark("PASS alternating GPU texture reuse");
        for(unsigned i=0;i<7;++i)if(!draw(103+i,i*30,0,255,120+i*40))return false;
        if(r.retired_count!=1||r.texture_evictions!=1||r.texture_cache_bytes!=8*256u||r.retired_bytes!=256u)return false;
        mark("PASS in-flight texture retirement");
    }else{
        if(r.retired_count||r.retired_bytes)return false;
        const auto hits=r.texture_cache_hits,uploads=r.texture_uploads;
        if(!draw(109,180,0,255,0)||r.texture_cache_hits!=hits+1||r.texture_uploads!=uploads)return false;
        mark("PASS synchronized retirement and persistent GPU hit");
    }
    return poe_ge_c3d_end_frame(&r);
}
// Ordered state coalescing: no primitive reordering, no crossing a
// texture, sampler, clip, clear or borrowed-buffer boundary.
static bool coalescing_frame(PoeGeC3DRenderer&r,C3D_RenderTarget*t,psprecomp::GuestMemory&mem){
    ben10::PspGeC3DStartupContext c;c.renderer=&r;c.target_width=240;c.target_height=400;c.depth_test=0;
    PoeGeState s;poe_ge_state_reset(&s);s.viewport_valid=1;s.has_texture_function=1;
    s.texture_function=3;s.has_vertex_type=1;s.vertex_type=0x800000;
    p3p3ds::ge::GeRegisters regs{};
    auto red=std::make_shared<const std::vector<uint8_t>>(256,255);
    auto blue=std::make_shared<const std::vector<uint8_t>>(256,128);
    uint8_t borrowed[256]{};
    ben10::PspGeHleTextureView none{},a{red->data(),256,8,8,501,true,false,red},
        b{blue->data(),256,8,8,502,true,false,blue},raw{borrowed,256,8,8,503,true};
    if(!poe_ge_c3d_begin_frame(&r,t))return false;
    C3D_RenderTargetClear(t,C3D_CLEAR_ALL,0x000000FF,0);
    const auto draws=r.pica_draw_calls,vertices=r.pica_vertices_submitted,overflow=r.vbo_overflow_triangles;
    auto batch=[&](const ben10::PspGeHleTextureView &tex,unsigned index){
        ben10::psp_ge_c3d_hle_state_callback(&c,mem,regs,s,tex);
        quad(c,(index%3)*160,255,255,255);
    };
    batch(none,0);
    s.vertex_address=0x08001000;s.index_address=0x08002000;s.primitive_count=6;s.has_primitive=1;
    batch(none,1); // identical GPU state despite different source metadata
    batch(a,2);batch(a,3); // same immutable texture
    s.texture_filter=1;batch(a,4); // sampler boundary
    batch(b,5); // texture boundary
    s.scissor_valid=1;s.scissor_x1=10;s.scissor_y1=10;s.scissor_x2=400;s.scissor_y2=200;
    batch(b,6); // clip boundary
    s.clear_mode=1;s.clear_mask=7;batch(none,7);batch(none,8); // never merge clears
    s.clear_mode=0;batch(none,9);
    batch(raw,10);batch(raw,11); // borrowed views never assumed identical
    ben10::psp_ge_c3d_present_prepared_batches(c);
    if(!poe_ge_c3d_end_frame(&r))return false;
    if(c.batches_presented!=12||c.batch_state_binds!=10||c.batch_state_reuse!=2||
       c.batch_state_bind_failures||c.batch_sequence_gaps||
       r.pica_draw_calls!=draws+10||r.pica_vertices_submitted!=vertices+72||
       r.vbo_overflow_triangles!=overflow)return false;
    mark("PASS ordered coalescing 12 batches 10 GPU draws 72 vertices");
    mark("PASS sampler texture clip clear borrowed boundaries");
    return true;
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
    if(!cache_frame(r,t,true)||!cache_frame(r,t,false)){mark("failed-cache");return 1;}
    // A borrowed caller's bytes must still be copied defensively.
    {
        ben10::PspGeC3DStartupContext borrowed;
        PoeGeState s{};p3p3ds::ge::GeRegisters regs{};
        uint8_t rgba[]={255,0,0,255};
        ben10::PspGeHleTextureView view{rgba,4,1,1,500,true};
        ben10::psp_ge_c3d_hle_state_callback(&borrowed,rt->memory(),regs,s,view);
        rgba[0]=0;
        if(borrowed.building_batch.texture_data()[0]!=255||
           borrowed.texture_copied_views!=1||borrowed.texture_bytes_copied!=4){mark("failed-borrowed");return 1;}
        mark("PASS borrowed texture defensive copy");
    }
    if(!coalescing_frame(r,t,rt->memory())){mark("failed-coalescing");return 1;}
    unsigned frames=0;
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        if(!frame(c,t,rt->memory())){mark("failed-frame");break;}
        if(++frames==60){
            if(c.batches_presented!=180||c.batch_sequence_gaps){mark("failed-sequence");break;}
            mark("PASS submitted batch sequence");
            if(c.texture_shared_views!=120||c.texture_copied_views||c.texture_bytes_avoided!=30720){mark("failed-shared");break;}
            mark("PASS 120 shared views zero copies 30720 bytes avoided");mark("all-pass");
        }
    }
    poe_ge_c3d_destroy(&r);C3D_RenderTargetDelete(t);C3D_Fini();gfxExit();return 0;
}
