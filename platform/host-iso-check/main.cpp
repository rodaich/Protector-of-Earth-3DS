// Host-only generic PSP ISO regression runner. No title-specific guest code,
// assets or executable data are compiled into this program.
#include "ben10_hle_modules.hpp"
#include "psp_memory_layout.hpp"
#include "psprecomp/elf32.hpp"
#include "psprecomp/runtime.hpp"
#include "p3p3ds/kernel_state.hpp"
#include "p3p3ds/input.hpp"
#include "p3p3ds/interpreter.hpp"
#include "p3p3ds/vfs.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <tuple>
#include <vector>

namespace {
using namespace psprecomp;
constexpr std::uint32_t base=0x08804000u, stack=0x09FFFF00u;
std::map<std::uint32_t,std::pair<std::string,std::uint32_t>> imports;
std::uint64_t calls_since_frame=0;
struct ImportSample { const std::string *library; std::uint32_t nid,pc,ra,a0,a1,a2,a3,result; };
ImportSample recent[32]{};
std::map<std::pair<std::string,std::uint32_t>,std::uint64_t> counts;
void invoke(Runtime &rt, AllegrexContext &ctx) {
    const auto &binding=imports.at(ctx.pc);
    const auto token=capture_runtime_execution_context();
    const auto pc=ctx.pc, ra=ctx.gpr[31];
    ImportSample sample{&binding.first,binding.second,pc,ra,ctx.gpr[4],ctx.gpr[5],ctx.gpr[6],ctx.gpr[7],0};
    rt.invoke_import(binding.first,binding.second,ctx);
    sample.result=ctx.gpr[2];
    recent[calls_since_frame%32]=sample;
    ++calls_since_frame;
    ++counts[binding];
    if(calls_since_frame==4096 || calls_since_frame%32768==0){
        std::vector<std::pair<std::uint64_t,std::pair<std::string,std::uint32_t>>> top;
        for(auto &entry:counts)top.emplace_back(entry.second,entry.first);
        std::sort(top.rbegin(),top.rend());
        std::cout<<"import-stall calls="<<calls_since_frame<<std::endl;
        for(size_t i=0;i<std::min<size_t>(top.size(),12);++i)
            std::printf("import-top %llu %s %08x\n",(unsigned long long)top[i].first,top[i].second.first.c_str(),top[i].second.second);
        for(size_t i=0;i<32;++i){
            const auto &x=recent[(calls_since_frame+i)%32];
            if(x.library)std::printf("import-recent %s %08x pc=%08x ra=%08x args=%08x,%08x,%08x,%08x out=%08x\n",x.library->c_str(),x.nid,x.pc,x.ra,x.a0,x.a1,x.a2,x.a3,x.result);
        }
        std::fflush(stdout);
    }
    if(!rt.stopped() && runtime_execution_context_matches(token) && ctx.pc==pc) ctx.pc=ra;
}
struct scripted_pad final:p3p3ds::input::InputSource {
    p3p3ds::input::PadState pad{};
    p3p3ds::input::PadState sample(std::uint64_t) override { return pad; }
};
void capture(GuestMemory &mem,const p3p3ds::hle::DisplayFramebufInfo &f, const std::filesystem::path &path) {
    if(!f.active || !f.topaddr || f.width!=480 || f.height!=272 || f.bufferwidth<480 || f.bufferwidth>2048 || f.pixelformat<0 || f.pixelformat>3) return;
    const unsigned bpp=f.pixelformat==3?4:2;
    const auto n=static_cast<std::size_t>(f.bufferwidth)*272*bpp;
    const auto *p=mem.raw_pointer(f.topaddr,n);
    if(!p)return;
    std::ofstream out(path,std::ios::binary);
    out<<"P6\n480 272\n255\n";
    auto expand=[](unsigned x,unsigned bits){return static_cast<char>(x*255/((1u<<bits)-1));};
    for(unsigned y=0;y<272;++y)for(unsigned x=0;x<480;++x){
        const auto *q=p+(static_cast<std::size_t>(y)*f.bufferwidth+x)*bpp;
        char rgb[3];
        if(bpp==4){rgb[0]=q[0];rgb[1]=q[1];rgb[2]=q[2];}
        else {
            const unsigned v=q[0]|(unsigned(q[1])<<8);
            if(f.pixelformat==0){rgb[0]=expand(v&31,5);rgb[1]=expand((v>>5)&63,6);rgb[2]=expand((v>>11)&31,5);}
            else if(f.pixelformat==1){rgb[0]=expand(v&31,5);rgb[1]=expand((v>>5)&31,5);rgb[2]=expand((v>>10)&31,5);}
            else {rgb[0]=expand(v&15,4);rgb[1]=expand((v>>4)&15,4);rgb[2]=expand((v>>8)&15,4);}
        }
        out.write(rgb,3);
    }
}
}
int main(int argc,char **argv) {
    if(argc!=3){std::cerr<<"usage: generic-iso-check <user ISO> <output directory>\n";return 2;}
    try {
        std::filesystem::path output=argv[2];
        std::filesystem::create_directories(output/"ms0/PSP/SAVEDATA");
        auto iso=std::make_shared<p3p3ds::vfs::IsoFileSystem>(argv[1]);
        std::vector<std::uint8_t> bytes;
        for(const char *name:{"PSP_GAME/SYSDIR/BOOT.BIN","PSP_GAME/SYSDIR/EBOOT.BIN"}){
            auto f=iso->open(name);
            std::uint8_t magic[4]{};
            if(f && f->size()>=4 && f->size()<64u*1024u*1024u && f->read(0,magic,4)==4 && !std::memcmp(magic,"\x7f" "ELF",4)){
                bytes.resize(f->size());
                if(f->read(0,bytes.data(),bytes.size())!=bytes.size()) throw std::runtime_error("short ELF read");
                break;
            }
        }
        if(bytes.empty())throw std::runtime_error("no compatible plaintext ELF");
        auto elf=Elf32Image::from_bytes(std::move(bytes));
        Runtime rt;rt.frontier_diagnostics=false;
        p3p3ds::KernelState kernel;
        auto rel=elf.load_and_relocate(rt.memory(),base);
        if(rel.unsupported||rel.invalid)throw std::runtime_error("invalid ELF relocations");
        const auto layout=ben10::configure_guest_memory(kernel,elf,base);
        std::printf("guest-memory heap=%08x..%08x stack=%08x..%08x free=%u\n",
            layout.heap_begin,layout.heap_end,layout.stack_begin,layout.stack_end,kernel.sysmem().total_free_memory());
        auto module=elf.find_module_info(rt.memory(),base);
        if(!module)throw std::runtime_error("ELF module missing");
        auto gp=module->gp;
        if(gp && gp<base)gp+=base;
        const auto entry=elf.runtime_entry(base);
        rt.memory().zero(0x09FF0000u,0x10000u);
        rt.cpu().gpr[26]=stack;rt.cpu().gpr[28]=gp;rt.cpu().gpr[29]=stack;rt.cpu().gpr[30]=stack;
        rt.cpu().gpr[31]=p3p3ds::hle::ThreadManager::kThreadReturnSentinel;
        kernel.umd().set_medium_present(true);
        kernel.io().mount("disc0:",iso);
        kernel.io().mount("ms0:",std::make_shared<p3p3ds::vfs::HostFileSystem>((output/"ms0").string()),true);
        kernel.savedata().root=(output/"ms0/PSP/SAVEDATA").string();
        kernel.threads().init_root_thread("root",entry,stack,gp);
        std::set<std::uint32_t> stubs;
        std::vector<std::tuple<std::string,std::uint32_t,std::uint32_t>> host;
        for(const auto &i:elf.scan_imports(rt.memory(),*module)){
            stubs.insert(i.stub_address);
            host.emplace_back(i.library,i.nid,i.stub_address);
            imports[i.stub_address]={i.library,i.nid};
            rt.register_function(i.stub_address,&invoke,i.library+"::interpreted");
        }
        elf=Elf32Image{};
        kernel.modules().set_host_imports(std::move(host));
        kernel.threads().set_import_stubs(std::move(stubs));
        auto input=std::make_shared<scripted_pad>();
        kernel.input().source=input;
        if(const char *script=std::getenv("PSP_TEST_INPUT_SCRIPT")){
            kernel.input().source=std::make_shared<p3p3ds::input::InputScript>(p3p3ds::input::InputScript::parse(script));
        }
        ben10::register_psp_hle_modules(rt,kernel,nullptr,nullptr,nullptr,nullptr,{});
        p3p3ds::Interpreter interp;
        p3p3ds::install_interpreter_fallback(&interp);
        std::uint64_t frames=0;
        const auto started=std::chrono::steady_clock::now();
        kernel.display().on_vblank=[&](const p3p3ds::hle::DisplayFramebufInfo &f) {
            ++frames;
            calls_since_frame=0;counts.clear();
            // Default compatibility probe: confirmation pulses followed by
            // alternating Start/confirm events; no modifications to guest code.
            input->pad.buttons=0;
            if(frames>=240 && frames%120<10)
                input->pad.buttons=(frames>=1560 && frames<2400 && (frames/120)%2)?p3p3ds::input::button::Start:p3p3ds::input::button::Cross;
            input->pad.analog_x=128;input->pad.analog_y=128;
            if(frames>=3000){
                const auto phase=(frames-3000)%480;
                if(phase<100)input->pad.analog_x=240;
                else if(phase<200)input->pad.analog_y=40;
                else if(phase<300)input->pad.analog_x=30;
                else if(phase<400)input->pad.analog_y=225;
                if(phase%40<8)input->pad.buttons|=p3p3ds::input::button::Square;
            }
            if(frames==1 || frames%60==0){
                std::cout<<"vblank="<<frames<<" instructions="<<interp.executed()<<" primitives="<<kernel.ge().renderer().stats().prims<<std::endl;
                capture(rt.memory(),f,output/("frame-"+std::to_string(frames)+".ppm"));
            }
            if(frames>=4800 || std::chrono::steady_clock::now()-started>std::chrono::seconds(180)){
                rt.stop("host regression limit");
                throw FrontierHalt{};
            }
        };
        std::cout<<"runtime-starting imports="<<imports.size()<<std::endl;
        try {rt.run(entry,~0ull);}catch(const FrontierHalt&){}
        std::cout<<"runtime-stopped reason="<<rt.stop_reason()<<" frames="<<frames<<" instructions="<<interp.executed()<<std::endl;
        p3p3ds::install_interpreter_fallback(nullptr);
        return frames?0:1;
    } catch(const std::exception &e) {std::cerr<<"boot-error: "<<e.what()<<std::endl;return 1;}
}
