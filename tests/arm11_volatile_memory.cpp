// Synthetic PSP volatile-memory lock regression: no game program or assets.
#include <3ds.h>
#include <cstdio>
#include <memory>
#include <sys/stat.h>
#include "ben10_hle_services.hpp"
#include "psprecomp/runtime.hpp"
#include "p3p3ds/kernel_state.hpp"
static const char* report="sdmc:/3ds/volatile-hle/report.txt";
static void mark(const char*s){if(auto*f=std::fopen(report,"a")){std::fprintf(f,"%s\n",s);std::fclose(f);}}
static bool run(){
    auto rt=std::make_unique<psprecomp::Runtime>();
    auto kernel=std::make_unique<p3p3ds::KernelState>();
    auto &tm=kernel->threads();auto &mem=rt->memory();
    const auto root=tm.init_root_thread("root",0x08000500,0x09FFF000,0);
    ben10::register_extra_psp_hle_services(*rt,*kernel);
    psprecomp::AllegrexContext ctx{};ctx.pc=0x08000500;ctx.gpr[31]=0x08000504;
    auto call=[&](const char*module,uint32_t nid,uint32_t type=0,uint32_t ptr=0,uint32_t size=0){
        ctx.gpr[4]=type;ctx.gpr[5]=ptr;ctx.gpr[6]=size;rt->invoke_import(module,nid,ctx);
        return ctx.gpr[2];
    };
    constexpr auto suspend="sceSuspendForUser";
    constexpr uint32_t lock=0x3E0271D3,trylock=0xA14F40B2,unlock=0xA569E425;
    constexpr uint32_t p=0x08001000,q=p+4;
    mem.store32(p,0xDEADBEEF);mem.store32(q,0xFEEDFACE);
    if(call(suspend,lock,1,p,q)!=0x80000107||mem.load32(p)!=0xDEADBEEF)return false;
    if(call(suspend,unlock)!=0x800201AE)return false;
    if(call(suspend,lock,0,p,q)!=0||mem.load32(p)!=0x08400000||mem.load32(q)!=0x00400000)return false;
    mem.store32(0x08400000,0x13579BDF);mem.store32(0x087FFFFC,0x2468ACE0);
    if(mem.load32(0x08400000)!=0x13579BDF||mem.load32(0x087FFFFC)!=0x2468ACE0)return false;
    if(call("scePower",0xFA97A599,0,p+8,q+8)!=0x802B0200||mem.load32(p+8)!=0)return false;
    mark("PASS address-size-contention");
    const auto worker1=tm.create_thread("waiter1",0x08002000,0x10,0x1000,0,0,mem);
    const auto worker2=tm.create_thread("waiter2",0x08003000,0x10,0x1000,0,0,mem);
    if(worker1<=0||worker2<=0)return false;
    if(tm.start_thread(worker1,0,0,mem,ctx)!=0||tm.current_thread_id()!=worker1)return false;
    ctx.gpr[31]=0x08002004;
    call(suspend,lock,0,p+8,q+8);
    if(tm.current_thread_id()!=root||tm.get_thread(worker1)->status!=p3p3ds::hle::InternalThreadState::Waiting)return false;
    if(tm.start_thread(worker2,0,0,mem,ctx)!=0||tm.current_thread_id()!=worker2)return false;
    ctx.gpr[31]=0x08003004;
    call(suspend,lock,0,p+16,q+16);
    if(tm.current_thread_id()!=root||tm.get_thread(worker2)->status!=p3p3ds::hle::InternalThreadState::Waiting)return false;
    call("scePower",0xB3EDD801);
    if(tm.current_thread_id()!=worker1||ctx.gpr[2]!=0||mem.load32(p+8)!=0x08400000||mem.load32(q+8)!=0x00400000)return false;
    if(tm.get_thread(worker2)->status!=p3p3ds::hle::InternalThreadState::Waiting||mem.load32(p+16)!=0)return false;
    if(call(suspend,unlock)!=0||tm.get_thread(worker2)->status!=p3p3ds::hle::InternalThreadState::Ready||
        tm.get_thread(worker2)->context.gpr[2]!=0||mem.load32(p+16)!=0x08400000||mem.load32(q+16)!=0x00400000)return false;
    if(call(suspend,trylock)!=0x802B0200||call(suspend,unlock)!=0)return false;
    mark("PASS FIFO blocking handoff");
    if(call("scePower",0x23C31FFE)!=0||call(suspend,trylock)!=0x802B0200)return false;
    ben10::register_extra_psp_hle_services(*rt,*kernel);
    if(call(suspend,trylock,0,p,q)!=0||call(suspend,unlock)!=0||call(suspend,unlock)!=0x800201AE)return false;
    mark("PASS aliases and reset");
    return !rt->stopped();
}
int main(){
    gfxInitDefault();consoleInit(GFX_BOTTOM,nullptr);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/volatile-hle",0777);std::remove(report);
    bool ok=false;try{ok=run();}catch(...){mark("exception");}
    mark(ok?"all-pass":"failed");std::puts(ok?"Volatile HLE: PASS":"Volatile HLE: FAIL");
    while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
    gfxExit();return ok?0:1;
}
