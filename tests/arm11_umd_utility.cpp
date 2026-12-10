// Synthetic, game-independent PSP UMD and module lifecycle regression.
#include <3ds.h>
#include <cstdio>
#include <memory>
#include <sys/stat.h>
#include "ben10_hle_modules.hpp"
#include "psprecomp/runtime.hpp"
#include "p3p3ds/kernel_state.hpp"
static const char* report="sdmc:/3ds/umd-utility/report.txt";
static void mark(const char*s){if(auto*f=std::fopen(report,"a")){std::fprintf(f,"%s\n",s);std::fclose(f);}}
#define CHECK(c) do { if (!(c)) { mark("FAIL " #c); return false; } } while(0)
static bool run(){
    auto rt=std::make_unique<psprecomp::Runtime>();
    auto kernel=std::make_unique<p3p3ds::KernelState>();
    auto &tm=kernel->threads();auto &mem=rt->memory();
    const auto root=tm.init_root_thread("root",0x08000500,0x09FFF000,0);
    ben10::register_psp_hle_modules(*rt,*kernel);
    psprecomp::AllegrexContext ctx{};ctx.pc=0x08000500;ctx.gpr[31]=0x08000504;
    auto call=[&](const char*module,uint32_t nid,uint32_t a=0,uint32_t b=0,uint32_t c=0){
        ctx.gpr[4]=a;ctx.gpr[5]=b;ctx.gpr[6]=c;rt->invoke_import(module,nid,ctx);
        return ctx.gpr[2];
    };
    constexpr uint32_t p=0x08001000,q=p+4;
    CHECK(call("sceSuspendForUser",0x3E0271D3,0,p,q)==0);
    CHECK(mem.load32(p)==0x08400000 && mem.load32(q)==0x00400000);
    CHECK(call("sceSuspendForUser",0xA569E425)==0);
    constexpr auto utility="sceUtility";
    constexpr uint32_t load=0x2A2B3DE0,unload=0xE49BFE92;
    CHECK(call(utility,unload,0x0301)==0x80111103);
    CHECK(call(utility,load,0x9999)==0x80111101);
    CHECK(call(utility,unload,0x9999)==0x80111101);
    CHECK(call(utility,load,0x0301)==0);
    CHECK(call(utility,load,0x0301)==0x80111102);
    CHECK(call(utility,load,0x0300)==0);
    CHECK(call(utility,unload,0x0301)==0);
    CHECK(call(utility,unload,0x0301)==0x80111103);
    CHECK(call(utility,load,0x0301)==0);
    CHECK(call(utility,unload,0x0301)==0);
    CHECK(call(utility,unload,0x0300)==0);
    mark("PASS full registry and utility lifecycle");
    constexpr auto umd="sceUmdUser";
    constexpr uint32_t stat=0x6B4A146C,wait=0x8EF08FCE,timer=0x56202973,cb=0x4A9E5E29,cancel=0x6AF9B50A,activate=0xC6183D47;
    CHECK(call(umd,stat)==1);
    CHECK(call(umd,wait,1)==0);
    CHECK(call(umd,wait,4)==0x80010016);
    kernel->umd().set_medium_present(true);
    CHECK(call(umd,stat)==0x12);
    CHECK(call(umd,wait,0x10)==0);
    const auto worker=tm.create_thread("reader",0x08002000,0x10,0x1000,0,0,mem);
    CHECK(worker>0);
    CHECK(tm.start_thread(worker,0,0,mem,ctx)==0 && tm.current_thread_id()==worker);
    ctx.gpr[31]=0x08002004;
    const auto uid=tm.create_callback("umd",0x08002100,0x1234);
    CHECK(uid>0);
    CHECK(call(umd,0xAEE7404D,uid)==0);
    call(umd,cb,0x20,0);
    CHECK(tm.current_thread_id()==root);
    CHECK(tm.get_thread(worker)->status==p3p3ds::hle::InternalThreadState::Waiting);
    const char alias[]="disc0:";
    for(unsigned i=0;i<sizeof(alias);++i)mem.store8(p+i,alias[i]);
    CHECK(call(umd,activate,3,p)==0x80010016);
    CHECK(tm.current_thread_id()==root);
    call(umd,activate,1,p);
    CHECK(tm.current_thread_id()==worker);
    CHECK(ctx.pc==0x08002100);
    CHECK(ctx.gpr[4]==1 && ctx.gpr[5]==0x32 && ctx.gpr[6]==0x1234);
    ctx.gpr[2]=0;tm.callback_returned(*rt,ctx);
    CHECK(ctx.pc==0x08002004 && ctx.gpr[2]==0);
    CHECK(call(umd,stat)==0x32);
    mark("PASS UMD activation callback");
    ctx.gpr[31]=0x08002008;
    call(umd,wait,1);
    CHECK(tm.current_thread_id()==root);
    call(umd,cancel);
    CHECK(tm.current_thread_id()==worker && ctx.gpr[2]==0x800201A9 && ctx.pc==0x08002008);
    for(unsigned i=0;i<2;++i){
        ctx.gpr[31]=0x0800200C+i*4;
        const auto before=tm.now();
        call(umd,i?cb:timer,1,1);
        CHECK(tm.current_thread_id()==root);
        CHECK(tm.get_thread(worker)->wait.deadline==before+(i?240:25));
        for(unsigned ticks=0;ticks<300 && tm.current_thread_id()!=worker;++ticks)tm.on_syscall_return(*rt,ctx);
        CHECK(tm.current_thread_id()==worker && ctx.gpr[2]==0x800201A8 && ctx.pc==0x0800200C+i*4);
    }
    mark("PASS UMD cancellation and timeout");
    CHECK(tm.notify_callback(*rt,uid,0xDEAD)==0);
    ctx.gpr[31]=0x08002018;
    call(umd,cb,0x20,0);
    CHECK(ctx.pc==0x08002100 && ctx.gpr[4]==1 && ctx.gpr[5]==0xDEAD);
    ctx.gpr[2]=0;tm.callback_returned(*rt,ctx);
    CHECK(ctx.pc==0x08002018 && ctx.gpr[2]==0);
    mark("PASS UMD ready callback");
    return !rt->stopped();
}
int main(){
    gfxInitDefault();consoleInit(GFX_BOTTOM,nullptr);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/umd-utility",0777);std::remove(report);
    bool ok=false;try{ok=run();}catch(...){mark("exception");}
    mark(ok?"all-pass":"failed");std::puts(ok?"UMD utility HLE: PASS":"UMD utility HLE: FAIL");
    while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
    gfxExit();return ok?0:1;
}
