#!/usr/bin/env python3
"""PRISM21: fused live State with exact PRISM20 packet/RAM/VRAM callbacks."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('bridge',type=Path);p.add_argument('out',type=Path);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
def one(s,x,y):assert s.count(x)==1,x;return s.replace(x,y)
s=(a.bridge/'engine.cpp').read_text();start=s.index('void copy_in(State&');end=s.index('\n}\nnamespace prism_backend::arm11',start);s=s[:start]+s[end:]
s=one(s,'extern "C" prism02::Outcome prism02_engine_run(prism02::Wire*wire,std::uint32_t budget){','extern "C" prism02::Outcome prism21_engine_run(State*state,bool(*pack_callback)(void*,std::uint32_t,std::uint32_t*),std::uint32_t budget){')
s=one(s,' State cpu{};copy_in(cpu,*wire);\n struct Back{prism02::Wire&w;State&s;~Back(){copy_out(w,s);}}back{*wire,cpu};',' State&cpu=*state;')
s=one(s,'wire->pack&&wire->pack(cpu.bridge_opaque,cpu.pc,cpu.gpr)','pack_callback&&pack_callback(cpu.bridge_opaque,cpu.pc,cpu.gpr)')
(a.out/'engine.cpp').write_text(s)
s=(a.bridge/'current.cpp').read_text();s='#include <prism_backend/runtime.hpp>\n#include "fused_context.hpp"\n'+s;s=one(s,'namespace prism02 {','extern "C" prism02::Outcome prism21_engine_run(prism_backend::State*,bool(*)(void*,std::uint32_t,std::uint32_t*),std::uint32_t);\nnamespace prism02 {')
start=s.index('void copy_to(Wire&');end=s.index('std::uint32_t read(',start);s=s[:start]+s[end:]
x=' Wire w{};copy_to(w,ctx);w.ram=m.raw_pointer(psprecomp::GuestMemory::kPhysicalBase,m.size());w.ram_base=psprecomp::GuestMemory::kPhysicalBase;w.ram_size=m.size();w.opaque=&m;w.read=read;w.write=write;w.pack=pack_callback;\n if(!w.ram||w.ram_size!=(32u<<20)){rt.stop("PRISM02 guest RAM layout mismatch");return;}\n struct Back{psprecomp::AllegrexContext&c;Wire&w;~Back(){copy_back(c,w);}}back{ctx,w};\n const auto o=prism02_engine_run(&w,4096);'
y=' prism_backend::State cpu{};prism09::copy_to(cpu,ctx);cpu.memory=m.raw_pointer(psprecomp::GuestMemory::kPhysicalBase,m.size());cpu.memory_base=psprecomp::GuestMemory::kPhysicalBase;cpu.memory_size=m.size();cpu.bridge_opaque=&m;cpu.bridge_read=read;cpu.bridge_write=write;cpu.direct_memory_access=false;\n if(!cpu.memory||cpu.memory_size!=(32u<<20)){rt.stop("PRISM02 guest RAM layout mismatch");return;}\n struct Back{psprecomp::AllegrexContext&c;prism_backend::State&s;~Back(){prism09::copy_back(c,s);}}back{ctx,cpu};\n const auto o=prism21_engine_run(&cpu,pack_callback,4096);'
s=one(s,x,y);(a.out/'current.cpp').write_text(s)
(a.out/'fused_context.hpp').write_bytes((Path(__file__).parent/'fused_context.hpp').read_bytes())
