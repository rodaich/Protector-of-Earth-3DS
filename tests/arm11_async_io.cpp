// Synthetic ISO9660 and PSP IO regression; no commercial executable or assets.
#include <3ds.h>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <vector>
#include <sys/stat.h>
#include "ben10_hle_modules.hpp"
#include "psprecomp/runtime.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "p3p3ds/vfs.hpp"
static const char* report="sdmc:/3ds/async-io/report.txt";
static const char* image="sdmc:/3ds/async-io/fixture.iso";
static void mark(const char*s){if(auto*f=std::fopen(report,"a")){std::fprintf(f,"%s\n",s);std::fclose(f);}}
#define CHECK(c) do { if (!(c)) { mark("FAIL " #c); return false; } } while(0)
static void both32(uint8_t*p,uint32_t v){
    for(unsigned i=0;i<4;++i){p[i]=uint8_t(v>>(i*8));p[7-i]=p[i];}
}
static unsigned rec(uint8_t*p,uint32_t lba,uint32_t size,bool dir,const char*name,unsigned n){
    unsigned len=33+n+((n%2)==0);
    p[0]=len;both32(p+2,lba);both32(p+10,size);p[25]=dir?2:0;p[28]=1;p[31]=1;p[32]=n;
    std::memcpy(p+33,name,n);return len;
}
static bool make_iso(unsigned bad){
    constexpr unsigned sector=2048;
    std::vector<uint8_t> bytes(22*sector);
    auto*p=bytes.data()+16*sector;
    p[0]=1;std::memcpy(p+1,"CD001",5);p[6]=1;both32(p+80,22);
    p[128]=0;p[129]=8;p[130]=8;p[131]=0;
    rec(p+156,20,bad==3?0xFFFFFFFFu:sector,true,"\0",1);
    auto*term=bytes.data()+17*sector;term[0]=255;std::memcpy(term+1,"CD001",5);term[6]=1;
    auto*d=bytes.data()+20*sector;
    d+=rec(d,20,sector,true,"\0",1);d+=rec(d,20,sector,true,"\1",1);
    rec(d,bad==1?0xFFFFFFFFu:21,8,false,"DATA.BIN;1",10);
    if (bad==2)d[32]=250;
    for(unsigned i=0;i<8;++i)bytes[21*sector+i]=uint8_t(0xA0+i);
    auto*f=std::fopen(image,"wb");if(!f)return false;
    auto written=std::fwrite(bytes.data(),1,bytes.size(),f);auto closed=std::fclose(f);
    return written==bytes.size() && closed==0;
}
static bool run(){
    using namespace p3p3ds;
    for(unsigned bad=1;bad<=3;++bad){
        CHECK(make_iso(bad));bool rejected=false;
        try{vfs::IsoFileSystem malformed(image);}catch(const std::runtime_error&){rejected=true;}
        CHECK(rejected);
    }
    CHECK(make_iso(0));
    auto iso=std::make_shared<vfs::IsoFileSystem>(image);
    CHECK(iso->file_count()==1 && iso->stat("data.bin")->size==8);
    auto rt=std::make_unique<psprecomp::Runtime>();
    auto kernel=std::make_unique<KernelState>();
    auto &io=kernel->io();auto &tm=kernel->threads();auto &mem=rt->memory();
    auto root=tm.init_root_thread("root",0x08000500,0x09FFF000,0);
    io.mount("DISC0:",iso);
    auto other=std::make_shared<vfs::HostFileSystem>("sdmc:/3ds/async-io");
    io.alias("disc0:/../",other);
    CHECK(io.resolve("disc0:/data.bin")->fs==iso && !io.resolve("disc0:/../data.bin"));
    io.mount("ms0:",other,true);
    CHECK(uint32_t(io.open("disc0:/data.bin",2))==0x8001001E);
    CHECK(uint32_t(io.open("ms0:/new.dat",0x202))==0x80020325);
    mark("PASS ISO extents and read-only mount safety");
    ben10::register_psp_hle_modules(*rt,*kernel);
    psprecomp::AllegrexContext ctx{};ctx.pc=0x08000500;ctx.gpr[31]=0x08000504;
    auto call=[&](uint32_t nid,uint32_t a=0,uint32_t b=0,uint32_t c=0,uint32_t d=0,uint32_t e=0){
        ctx.gpr[4]=a;ctx.gpr[5]=b;ctx.gpr[6]=c;ctx.gpr[7]=d;ctx.gpr[8]=e;rt->invoke_import("IoFileMgrForUser",nid,ctx);
        return ctx.gpr[2];
    };
    constexpr uint32_t p=0x08001000,out=0x08001100,buf=0x08001200;
    auto path=[&](const char*s){for(unsigned i=0;i<=std::strlen(s);++i)mem.store8(p+i,s[i]);};
    constexpr uint32_t open=0x89AA9906,stat=0xCB05F8D6,read=0xA0B5A7C2,seek=0x68963324,
        seek64=0x27EB27B8,aseek=0x1B385D8F,close=0xFF5940B6,poll=0x3251EA56;
    path("disc0:/DATA.BIN");
    auto fd=call(open,p,1);
    CHECK(fd>=3 && fd<64);
    mem.store32(out,0xDEADBEEF);mem.store32(out+4,0xCAFEBABE);
    CHECK(call(stat,fd,1,out)==1 && mem.load32(out)==0xDEADBEEF);
    CHECK(call(seek,fd,0,0)==0x80020329);
    auto deadline=io.get(fd)->async.complete_at;
    call(stat,fd,0,out); // wait retries the stub after virtual deadline
    CHECK(tm.current_thread_id()==root && tm.now()>=deadline && io.get(fd)->async.pending);
    CHECK(call(stat,fd,0,out)==0 && mem.load32(out)==fd && mem.load32(out+4)==0);
    CHECK(call(stat,fd,1,out)==0x8002032A);
    mark("PASS async open poll and wait ABI");
    CHECK(call(seek,fd,uint32_t(-3),2)==5);
    for(unsigned i=0;i<8;++i)mem.store8(buf+i,0xCC);
    CHECK(call(read,fd,buf,8)==0 && call(poll,fd,out)==1 && call(close,fd)==0x80020329);
    deadline=io.get(fd)->async.complete_at;
    while(tm.now()<deadline)tm.on_syscall_return(*rt,ctx);
    CHECK(call(stat,fd,1,0)==0x800200D3 && io.get(fd)->async.pending);
    CHECK(call(stat,fd,1,out)==0 && mem.load32(out)==3 && mem.load32(out+4)==0);
    CHECK(mem.load8(buf)==0xA5 && mem.load8(buf+1)==0xA6 && mem.load8(buf+2)==0xA7 && mem.load8(buf+3)==0xCC);
    CHECK(io.get(fd)->position==8);
    CHECK(call(aseek,fd,uint32_t(-2),1)==0);
    deadline=io.get(fd)->async.complete_at;while(tm.now()<deadline)tm.on_syscall_return(*rt,ctx);
    CHECK(call(poll,fd,out)==0 && mem.load32(out)==6 && mem.load32(out+4)==0);
    CHECK(call(seek,fd,uint32_t(-1),0)==0x80010016 && io.get(fd)->position==6);
    CHECK(call(seek64,fd,0,0xFFFFFFFFu,0x7FFFFFFFu,0)==0xFFFFFFFFu && ctx.gpr[3]==0x7FFFFFFF);
    CHECK(call(seek64,fd,0,1,0,1)==0x80010016 && ctx.gpr[3]==0xFFFFFFFFu);
    CHECK(io.get(fd)->position==0x7FFFFFFFFFFFFFFFull);
    CHECK(call(0x6A638D83,fd,buf,1)==0);
    mark("PASS partial read signed seek and overflow rejection");
    CHECK(call(close,fd)==0);
    deadline=io.get(fd)->async.complete_at;while(tm.now()<deadline)tm.on_syscall_return(*rt,ctx);
    CHECK(call(stat,fd,1,out)==0 && mem.load32(out)==0 && !io.get(fd));
    path("disc0:/missing.bin");fd=call(open,p,1);
    CHECK(fd>=3 && fd<64 && call(read,fd,buf,8)==0x80020329);
    deadline=io.get(fd)->async.complete_at;while(tm.now()<deadline)tm.on_syscall_return(*rt,ctx);
    CHECK(call(stat,fd,1,out)==0 && mem.load32(out)==0x80010002u && mem.load32(out+4)==0xFFFFFFFFu);
    CHECK(!io.get(fd) && call(poll,fd,out)==0x80020323);
    mark("PASS async close and failed-open descriptor cleanup");
    return !rt->stopped();
}
// Optional read-only probe of an owner-supplied PSP ISO. Only standard
// filesystem metadata is read; no executable is loaded and no assets exported.
static bool probe_supplied_iso(){
    constexpr const char* supplied="sdmc:/3ds/async-io/owner-supplied.iso";
    struct stat st{};
    if(::stat(supplied,&st)!=0)return true; // ordinary synthetic-only run
    using namespace p3p3ds;
    auto iso=std::make_shared<vfs::IsoFileSystem>(supplied);
    CHECK(iso->file_count()>0);
    const auto param=iso->stat("PSP_GAME/PARAM.SFO");
    const auto eboot=iso->stat("PSP_GAME/SYSDIR/EBOOT.BIN");
    CHECK(param && param->size>=4 && eboot && eboot->size>0);
    mark("PASS supplied ISO filesystem and standard PSP paths");
    auto rt=std::make_unique<psprecomp::Runtime>();
    auto kernel=std::make_unique<KernelState>();
    auto &io=kernel->io();auto &mem=rt->memory();
    kernel->threads().init_root_thread("probe",0x08000500,0x09FFF000,0);
    io.mount("disc0:",iso);
    CHECK(uint32_t(io.open("disc0:/PSP_GAME/PARAM.SFO",2))==0x8001001E);
    ben10::register_psp_hle_modules(*rt,*kernel);
    psprecomp::AllegrexContext ctx{};ctx.pc=0x08000500;ctx.gpr[31]=0x08000504;
    auto call=[&](uint32_t nid,uint32_t a,uint32_t b=0,uint32_t c=0){
        ctx.gpr[4]=a;ctx.gpr[5]=b;ctx.gpr[6]=c;rt->invoke_import("IoFileMgrForUser",nid,ctx);
        return ctx.gpr[2];
    };
    constexpr uint32_t p=0x08001000,buf=0x08001200;
    const char *path="disc0:/PSP_GAME/PARAM.SFO";
    for(unsigned i=0;i<=std::strlen(path);++i)mem.store8(p+i,path[i]);
    const auto fd=call(0x109F50BC,p,1);
    CHECK(fd>=3 && fd<64);
    CHECK(call(0x6A638D83,fd,buf,4)==4 && mem.load32(buf)==0x46535000u);
    CHECK(call(0x810C4BC3,fd)==0);
    CHECK(!rt->stopped());
    char line[96];std::snprintf(line,sizeof line,"supplied_iso_files=%zu",iso->file_count());mark(line);
    mark("PASS supplied ISO read-only PSP HLE metadata access");
    return true;
}
int main(){
    gfxInitDefault();consoleInit(GFX_BOTTOM,nullptr);
    mkdir("sdmc:/3ds",0777);mkdir("sdmc:/3ds/async-io",0777);std::remove(report);
    bool ok=false;try{ok=run()&&probe_supplied_iso();}catch(const std::exception&e){mark(e.what());mark("exception");}catch(...){mark("exception");}
    std::remove(image);mark(ok?"all-pass":"failed");std::puts(ok?"PSP ISO IO: PASS":"PSP ISO IO: FAIL");
    while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}
    gfxExit();return ok?0:1;
}
