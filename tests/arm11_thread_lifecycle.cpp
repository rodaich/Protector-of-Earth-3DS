// Synthetic PSP thread and time ABI regression: no commercial game program or assets.
#include <3ds.h>
#include <cstdio>
#include <memory>
#include <sys/stat.h>
#include "ben10_hle_modules.hpp"
#include "psprecomp/runtime.hpp"
#include "p3p3ds/kernel_state.hpp"
static const char* report="sdmc:/3ds/thread-lifecycle/report.txt";
static void mark(const char*s){if(auto*f=std::fopen(report,"a")){std::fprintf(f,"%s\n",s);std::fclose(f);}}
#define CHECK(c) do { if (!(c)) { mark("FAIL " #c); return false; } } while(0)
static bool run(){
    auto rt=std::make_unique<psprecomp::Runtime>();
    auto kernel=std::make_unique<p3p3ds::KernelState>();
    auto &tm=kernel->threads();auto &mem=rt->memory();
    auto root=tm.init_root_thread("root",0x08000500,0x09FFF000,0);
    ben10::register_psp_hle_modules(*rt,*kernel);
    psprecomp::AllegrexContext ctx{};ctx.pc=0x08000500;ctx.gpr[31]=0x08000504;ctx.gpr[29]=0x09FFF000;
    auto call=[&](uint32_t nid,uint32_t a=0,uint32_t b=0,uint32_t c=0){
        ctx.gpr[4]=a;ctx.gpr[5]=b;ctx.gpr[6]=c;rt->invoke_import("ThreadManForUser",nid,ctx);
        return ctx.gpr[2];
    };
    constexpr uint32_t clock=0xDB738F35,checkstack=0xD13BDE95,freestack=0x52089CA1,exitstatus=0x3B183E26;
    constexpr uint32_t stop=0x616403BA,stopdelete=0x383F7BCC;
    constexpr uint32_t p=0x08001000;
    for(int n=0;n<27;++n)tm.on_syscall_return(*rt,ctx);
    const auto now=tm.now();
    mem.store32(p,0xDEADBEEF);mem.store32(p+4,0xFEEDFACE);mem.store32(p+8,0xCAFEBABE);
    CHECK(call(clock,p)==0 && mem.load32(p)==uint32_t(now) && mem.load32(p+4)==uint32_t(now>>32));
    CHECK(mem.load32(p+8)==0xCAFEBABE);
    CHECK(call(clock,p+1)==0x800200D3 && call(clock,0)==0x800200D3);
    CHECK(call(checkstack)==0xF000u);
    auto victim=tm.create_thread("victim",0x08002000,0x10,0x1000,0,0,mem);
    CHECK(victim>0);
    auto base=tm.get_thread(victim)->stack_address;
    CHECK(call(freestack,victim)==0xEF0);
    mem.store8(base+0x113,0);CHECK(call(freestack,victim)==0x100);
    CHECK(call(freestack,0x7FFFFFFF)==0x80020198);
    CHECK(call(exitstatus,victim)==0x800201A2);
    CHECK(call(exitstatus,root)==0x800201A4);
    mark("PASS system clock pointer ABI and stack watermarks");
    // One-shot alarm dispatch and cancellation using the real scheduler.
    auto alarm=call(0x6652B8CA,5,0x08002200,0xABCD);
    CHECK(int32_t(alarm)>0);
    for(unsigned i=0;i<5;++i)tm.on_syscall_return(*rt,ctx);
    CHECK(ctx.pc==0x08002200 && ctx.gpr[4]==0xABCD);
    ctx.gpr[2]=0;tm.guest_call_returned(*rt,ctx);
    CHECK(ctx.pc==0x08000500);
    CHECK(call(0x7E65B999,alarm)==0x8002019F);
    alarm=call(0x6652B8CA,8,0x08002200,0x1111);
    CHECK(int32_t(alarm)>0 && call(0x7E65B999,alarm)==0);
    for(unsigned i=0;i<10;++i)tm.on_syscall_return(*rt,ctx);
    CHECK(ctx.pc==0x08000500);
    mark("PASS alarm expiration and cancellation");
    CHECK(call(stop,root)==0x80020197 && call(stopdelete,0)==0x80020197);
    CHECK(call(stop,victim)==0x800201A2);
    CHECK(tm.start_thread(victim,0,0,mem,ctx)==0 && tm.current_thread_id()==victim);
    CHECK(call(checkstack)==ctx.gpr[29]-base);
    auto callback=tm.create_callback("owned",0x08002100,0);
    auto mutex=tm.create_mutex("owned mutex",0,1), sema=tm.create_sema("victim wait",0,0,1);
    CHECK(callback>0 && mutex>0 && sema>0);
    ctx.gpr[31]=0x08002004;
    CHECK(!tm.wait_sema(*rt,ctx,sema,1,0,false).has_value() && tm.current_thread_id()==root);
    CHECK(tm.get_sema(sema)->waiters.size()==1);
    auto observer=tm.create_thread("observer",0x08003000,0x0F,0x1000,0,0,mem);
    CHECK(tm.start_thread(observer,0,0,mem,ctx)==0 && tm.current_thread_id()==observer);
    ctx.gpr[31]=0x08003004;
    CHECK(!tm.wait_thread_end(*rt,ctx,victim,0,false).has_value() && tm.current_thread_id()==root);
    auto waiter=tm.create_thread("mutex waiter",0x08004000,0x12,0x1000,0,0,mem);
    CHECK(tm.start_thread(waiter,0,0,mem,ctx)==0 && tm.current_thread_id()==waiter);
    ctx.gpr[31]=0x08004004;
    CHECK(!tm.lock_mutex(*rt,ctx,mutex,1,0,false).has_value() && tm.current_thread_id()==root);
    call(stopdelete,victim);
    CHECK(tm.current_thread_id()==observer && ctx.gpr[2]==0x800201ACu && ctx.pc==0x08003004);
    CHECK(!tm.get_thread(victim) && !tm.get_callback(callback));
    CHECK(tm.get_sema(sema)->waiters.empty());
    CHECK(tm.get_mutex(mutex)->owner==waiter && tm.get_mutex(mutex)->count==1 && tm.get_mutex(mutex)->waiters.empty());
    CHECK(call(stopdelete,victim)==0x80020198);
    mark("PASS termination removes waiters and releases mutex");
    auto restart=tm.create_thread("restart",0x08005000,0x30,0x1000,0,0,mem);
    CHECK(tm.start_thread(restart,0,0,mem,ctx)==0 && tm.current_thread_id()==observer);
    auto rb=tm.get_thread(restart)->stack_address;
    mem.store8(rb+0x110,0);
    CHECK(call(stop,restart)==0 && call(exitstatus,restart)==0x800201AC);
    CHECK(call(stop,restart)==0x800201A2);
    CHECK(tm.start_thread(restart,0,0,mem,ctx)==0 && tm.current_thread_id()==observer);
    CHECK(call(freestack,restart)==0xEF0 && call(exitstatus,restart)==0x800201A4);
    CHECK(call(stopdelete,restart)==0 && !tm.get_thread(restart));
    mark("PASS terminate restart and deletion");
    return !rt->stopped();
}
int main(){
    gfxInitDefault();consoleInit(GFX_BOTTOM,nullptr);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/thread-lifecycle",0777);std::remove(report);
    bool ok=false;try{ok=run();}catch(...){mark("exception");}
    mark(ok?"all-pass":"failed");std::puts(ok?"Thread HLE: PASS":"Thread HLE: FAIL");
    while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
    gfxExit();return ok?0:1;
}
