// Independent generic HLE texture regression; no game input required.
#include <3ds.h>
#include <bit>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <sys/stat.h>
#include "ben10_hle_modules.hpp"
#include "psp_ge_hle_renderer.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "psprecomp/runtime.hpp"
namespace {
const char *report="sdmc:/3ds/dxt-hle/report.txt";
void require(bool b,const char *why){if(!b)throw std::runtime_error(why);}
void mark(const char *s){auto *f=std::fopen(report,"a");require(f,"report");std::fprintf(f,"%s\n",s);std::fclose(f);}
struct Capture {unsigned calls{},valid{};bool hit{};std::shared_ptr<const std::vector<uint8_t>> owner{};std::uint8_t first[4]{};};
void triangle(void*,const PoeGePipelineVertex*,const PoeGePipelineVertex*,const PoeGePipelineVertex*){}
void state(void *user,psprecomp::GuestMemory&,const p3p3ds::ge::GeRegisters&,const PoeGeState&,const ben10::PspGeHleTextureView &tex){
    auto &c=*static_cast<Capture*>(user);++c.calls;
    if(!tex.valid)return;
    require(tex.width==4&&tex.height==4&&tex.size==64,"texture dimensions");
    require(tex.owner&&tex.owner->data()==tex.rgba&&tex.owner->size()==tex.size,"immutable texture owner");
    ++c.valid;c.hit=tex.cache_hit;c.owner=tex.owner;std::memcpy(c.first,tex.rgba,4);
}
void run(){
    auto rt=std::make_unique<psprecomp::Runtime>();
    auto kernel=std::make_unique<p3p3ds::KernelState>();
    Capture capture{};
    ben10::register_psp_hle_modules(*rt,*kernel,triangle,&capture,state,&capture);
    auto &mem=rt->memory();
    const float verts[15]={0,0,-.5f,-.5f,0,1,0,.5f,-.5f,0,.5f,1,0,.5f,0};
    for(unsigned i=0;i<15;++i)mem.store32(0x08000300u+4*i,std::bit_cast<std::uint32_t>(verts[i]));
    // PSP memory order: selector words, RGB565 endpoints, then alpha.
    const uint32_t blocks[3][4]={{0,0x0000f800u,0,0},{0,0x000007e0u,0xffffffffu,0xffffffffu},{0,0x0000001fu,0,0x00ff0000u}};
    const uint8_t rgb[3][3]={{255,0,0},{0,255,0},{0,0,255}};
    uint8_t decoded[3][3]{};
    for(unsigned i=0;i<3;i++){
        unsigned fmt=8+i;
        for(unsigned j=0;j<4;j++)mem.store32(0x08002000u+j*4,blocks[i][j]);
        unsigned list=0x08004000u+i*0x100u,cursor=list;
        auto command=[&](uint32_t op,uint32_t arg){mem.store32(cursor,(op<<24)|arg);cursor+=4;};
        command(0x10,0x80000);command(0x12,0x183);command(0x01,0x300);
        command(0x1E,1);command(0xA0,0x2000);command(0xA8,0x080004);
        command(0xB8,0x202);command(0xC2,0);command(0xC3,fmt);
        command(0x04,0x00030003);command(0x0C,0);
        psprecomp::AllegrexContext ctx{};ctx.gpr[4]=list;ctx.gpr[6]=0xffffffffu;
        rt->invoke_import("sceGe_user",0xAB49E76Au,ctx);
        require(static_cast<int32_t>(ctx.gpr[2])>0,"GE enqueue");
        require(capture.valid==i+1,"DXT texture rejected (no CLUT loaded)");
        require(std::memcmp(capture.first,rgb[i],3)==0&&capture.first[3]==255,"decoded pixel mismatch");
        std::memcpy(decoded[i],capture.first,3);
        char line[32];std::snprintf(line,sizeof line,"PASS format=%u",fmt);mark(line);std::puts(line);
    }
    // Alternate independent source addresses; a guest write at the same
    // address must invalidate the old decoded pixels immediately.
    unsigned calls=0;
    auto sample=[&](unsigned address,unsigned color,bool hit){
        mem.store32(0x08000000u+address,0u);
        mem.store32(0x08000000u+address+4u,color);
        unsigned list=0x08006000u+0x100u*calls++,cursor=list;
        auto command=[&](uint32_t op,uint32_t arg){mem.store32(cursor,(op<<24)|arg);cursor+=4;};
        command(0x10,0x80000);command(0x12,0x183);command(0x01,0x300);
        command(0x1E,1);command(0xA0,address);command(0xA8,0x080004);
        command(0xB8,0x202);command(0xC2,0);command(0xC3,8);
        command(0x04,0x00030003);command(0x0C,0);
        const unsigned previous=capture.valid;
        psprecomp::AllegrexContext ctx{};ctx.gpr[4]=list;ctx.gpr[6]=0xffffffffu;
        rt->invoke_import("sceGe_user",0xAB49E76Au,ctx);
        require(static_cast<int32_t>(ctx.gpr[2])>0&&capture.valid==previous+1,"cache sample enqueue");
        require(capture.hit==hit,"cache hit/miss mismatch");
        const unsigned index=color==0xf800u?0u:(color==0x07e0u?1u:2u);
        require(std::memcmp(capture.first,rgb[index],3)==0&&capture.first[3]==255,"cache pixel mismatch");
    };
    sample(0x10000,0xf800,false);auto retained_red=capture.owner;
    sample(0x11000,0x07e0,false);auto retained_green=capture.owner;
    sample(0x10000,0xf800,true);require(capture.owner==retained_red,"red snapshot not reused");
    sample(0x11000,0x07e0,true);require(capture.owner==retained_green,"green snapshot not reused");
    mark("PASS alternating decoded texture reuse");
    sample(0x10000,0x001f,false);auto retained_blue=capture.owner;
    require(retained_blue!=retained_red,"mutation must create new snapshot");
    sample(0x10000,0x001f,true);require(capture.owner==retained_blue,"blue snapshot not reused");
    mark("PASS guest texture mutation");
    for(unsigned i=0;i<8;i++)sample(0x12000+i*0x1000,0xf800,false);
    sample(0x10000,0x001f,false);
    sample(0x10000,0x001f,true);
    mark("PASS decoded texture LRU eviction");
    require(capture.owner!=retained_blue,"evicted snapshot should not be reused");
    require(std::memcmp(retained_red->data(),rgb[0],3)==0 &&
            std::memcmp(retained_green->data(),rgb[1],3)==0 &&
            std::memcmp(retained_blue->data(),rgb[2],3)==0,"retained snapshots corrupted");
    mark("PASS immutable snapshots survive mutation and eviction");
    unsigned frames=0;
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        u16 w,h;auto *fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&w,&h);
        require(w==240&&h==400,"screen dimensions");
        for(unsigned x=0;x<400;x++)for(unsigned y=0;y<240;y++){
            auto *p=fb+(x*240+239-y)*3;auto *c=decoded[x*3/400];p[0]=c[2];p[1]=c[1];p[2]=c[0];
        }
        gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();
        if(++frames==30)mark("all-pass");
    }
}
}
int main(){
    gfxInitDefault();gfxSetDoubleBuffering(GFX_TOP,true);consoleInit(GFX_BOTTOM,nullptr);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/dxt-hle",0777);std::remove(report);
    try{run();}catch(const std::exception&e){mark(e.what());mark("failed");std::puts(e.what());while(aptMainLoop())gspWaitForVBlank();}
    gfxExit();return 0;
}
