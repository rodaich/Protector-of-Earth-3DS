// Generic HLE import -> guest VRAM -> native top-screen regression.
#include <3ds.h>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <sys/stat.h>
#include "psprecomp/runtime.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "psp_hle_scanout.hpp"

namespace {
constexpr const char *dir="sdmc:/3ds/hle-scanout/";
constexpr const char *report="sdmc:/3ds/hle-scanout/report.txt";
constexpr std::uint32_t A=0x04000000u, Span=512u*272*4, B=A+Span;
std::uint8_t output[400*240*3];
void require(bool ok, const char *why){if(!ok)throw std::runtime_error(why);}
void mark(const char *s){auto *f=std::fopen(report,"a");require(f!=nullptr,"report file");std::fprintf(f,"%s\n",s);std::fclose(f);}
bool ready(unsigned n){char path[128];std::snprintf(path,sizeof path,"%sadvance%u",dir,n);auto *f=std::fopen(path,"r");if(!f)return false;std::fclose(f);return true;}
void present(){
    u16 w,h;auto *fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&w,&h);
    require(w==240 && h==400,"native dimensions");
    std::memcpy(fb,output,sizeof output);gfxFlushBuffers();gfxSwapBuffers();gspWaitForVBlank();
}
void expect(unsigned r,unsigned g,unsigned b){
    const auto *p=output+(200*240+119)*3;
    require(p[0]==b&&p[1]==g&&p[2]==r,"pixel mismatch");
}
void run(){
    auto runtime=std::make_unique<psprecomp::Runtime>();
    auto kernel=std::make_unique<p3p3ds::KernelState>();
    p3p3ds::hle::register_display_module(*runtime,*kernel);
    auto call=[&](std::uint32_t nid,std::uint32_t a=0,std::uint32_t b=0,std::uint32_t c=0,std::uint32_t d=0){
        psprecomp::AllegrexContext ctx{};
        ctx.gpr[4]=a;ctx.gpr[5]=b;ctx.gpr[6]=c;ctx.gpr[7]=d;
        runtime->invoke_import("sceDisplay",nid,ctx);
        require(ctx.gpr[2]==0,"display import failure");
    };
    auto &mem=runtime->memory();
    require(mem.contains(A,Span)&&mem.contains(B,Span),"VRAM mapping");
    auto fill=[&](std::uint32_t addr,std::uint32_t rgba){
        for(std::uint32_t off=0;off<Span;off+=4)mem.store32(addr+off,rgba);
    };
    fill(A,0xff0000ffu);fill(B,0xffff0000u);
    call(0x0E20F177u,0,480,272);
    call(0x289D82FEu,A,512,3,0);
    call(0x289D82FEu,B|0x40000000u,512,3,1);
    constexpr std::uint32_t p=0x08001000u;
    call(0xEEDA2E54u,p,p+4,p+8,0);
    require(mem.load32(p)==A&&mem.load32(p+4)==512&&mem.load32(p+8)==3,"get active");
    call(0xEEDA2E54u,p,p+4,p+8,1);
    require(mem.load32(p)==(B|0x40000000u),"get pending");
    mark("PASS set-get-imports");
    using psp_scanout_bridge::Result;
    auto latest=Result::invalid;
    auto &display=kernel->display();
    display.on_vblank=[&](const p3p3ds::hle::DisplayFramebufInfo &info){
        latest=psp_scanout_bridge::render(mem,info,output,sizeof output);
    };
    require(psp_scanout_bridge::render(mem,display.framebuf(0),output,sizeof output)==Result::presented,"initial render");
    expect(255,0,0);mark("PASS initial-buffer");
    unsigned stage=0,frames=0;
    while(aptMainLoop()){
        hidScanInput();if(hidKeysDown()&KEY_START)break;
        present();
        if(++frames==30){
            const char *labels[]={"phase=red-active","phase=blue-vblank","phase=green-live","phase=black-disabled"};
            mark(labels[stage]);std::puts(labels[stage]);
        }
        if(stage<3&&frames>=30&&ready(stage+1)){
            if(stage==0){
                display.advance_vblank();
                require(latest==Result::presented&&display.vcount()==1,"vblank callback");
                expect(0,0,255);mark("PASS vblank-callback");
                auto bad=display.framebuf(0);bad.topaddr=0x40000000u;
                require(psp_scanout_bridge::render(mem,bad,output,sizeof output)==Result::invalid,"invalid address");
                expect(0,0,255);mark("PASS invalid-preserves-output");
            }
            if(stage==1){
                fill(B,0xff00ff00u);
                display.advance_vblank();require(latest==Result::presented,"live callback");expect(0,255,0);mark("PASS live-vram");
            }
            if(stage==2){
                call(0x289D82FEu,0,0,0,1);display.advance_vblank();
                require(latest==Result::disabled,"disable");expect(0,0,0);mark("PASS disabled");
                mark("all-pass");
            }
            ++stage;frames=0;
        }
    }
    display.on_vblank={};
}
}
int main(){
    gfxInitDefault();gfxSetDoubleBuffering(GFX_TOP,true);consoleInit(GFX_BOTTOM,nullptr);
    mkdir("sdmc:/3ds",0777);mkdir(dir,0777);std::remove(report);
    try {run();}catch(const std::exception &e){mark(e.what());mark("failed");std::puts(e.what());while(aptMainLoop())gspWaitForVBlank();}
    gfxExit();return 0;
}
