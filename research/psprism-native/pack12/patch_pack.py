#!/usr/bin/env python3
"""Hybrid direct engine: intercept the four already proven original V445 pack entries.
Original generated source/assembly stays owner-local. Metadata extracted from actual compiled stable unit.
"""
import argparse,json,re,shutil
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('bridge',type=Path);p.add_argument('full',type=Path);p.add_argument('stable_unit49',type=Path);p.add_argument('out',type=Path);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
def once(s,x,y):assert s.count(x)==1,x;return s.replace(x,y)
s=a.stable_unit49.read_text();matches=re.findall(r'(?m)^L_([0-9A-F]{8}):\n    if \(psp::v445::pack<([^>]+)>\(ctx,aot_mem,\[&\]\(std::uint32_t a,std::uint32_t x\)\{return rt\.memory\(\)\.aot_load_word_right\(a,x\);\}\)\) goto L_([0-9A-F]{8});',s);assert len(matches)==4 and {x[2] for x in matches}=={'088C96A8'}
rows=[(int(pc,16),templ,int(tail,16))for pc,templ,tail in matches];assert [x[0]for x in rows]==[0x088c960c,0x088c96b0,0x088c9768,0x088c983c]
# Metadata only. Existing generic stable helper is used as-is.
header='''#pragma once\n#include <cstdint>\nnamespace prism12 {\ninline constexpr std::uint32_t tail=0x088c96a8u;\ninline constexpr int pack_index(std::uint32_t pc){switch(pc&0x1fffffffu){'''+''.join(f'case 0x{pc:08x}u:return {i};'for i,(pc,_,_)in enumerate(rows))+'''default:return -1;}}\n}\n''';(a.out/'pack_entries.hpp').write_text(header)
asm=(a.full/'native.S').read_text();resumes=[]
for i,(pc,_,_)in enumerate(rows):
 label=f'.Lpc{pc}:';assert asm.count(label+'\n')==1;assert asm.count(f'.word .Lpc{pc}-.\n')==1 # entry is a complete block; no transient register reload
 resume=f'.Lprism12_pack_resume_{i}';resumes.append(resume)
 # Both direct and indirect native branches hit the explicit bridge boundary.
 # A refusal resumes the exact original code with untouched guest state.
 asm=asm.replace(label+'\n',label+f'\nldr r1,[pc]\nb .Lexit\n.word {pc|0x20000000}\n{resume}:\n',1)
asm+='\n.section .rodata\n.p2align 2\n.global prism12_pack_resume\nprism12_pack_resume:\n'+''.join('.word '+x+'\n'for x in resumes)+'\n.text\n'
(a.out/'native.S').write_text(asm)
w=(a.bridge/'wire.hpp').read_text();q=' void(*write)(void*,unsigned,std::uint32_t,std::uint32_t){};';w=once(w,q,q+'\n bool(*pack)(void*,std::uint32_t,std::uint32_t*){};');(a.out/'wire.hpp').write_text(w)
s=(a.bridge/'engine.cpp').read_text();s='#include "pack_entries.hpp"\n'+s;z='extern "C" const Range psprism_arm11_ranges[];';s=once(s,z,z+'\nextern "C" const void* prism12_pack_resume[];')
z='   const auto fragment=reinterpret_cast<const void*>(reinterpret_cast<std::uintptr_t>(slot)+*slot);';s=once(s,z,z+'''\n   const int pack=prism12::pack_index(cpu.pc);
   // State already owns the live GPR values after a native entry exit. The
   // existing original pack helper touches only those GPRs and guarded RAM.
   // No additional outer dispatch or VFPU/FPR context transfer is required.
   if(pack>=0&&wire->pack&&wire->pack(cpu.bridge_opaque,cpu.pc,cpu.gpr)){
    if(budget)--budget;cpu.pc=prism12::tail;continue;
   }
   const auto*entry=pack>=0?prism12_pack_resume[pack]:fragment;''')
s=once(s,'psprism_arm11_enter(cpu.gpr,fragment,&ram,&budget)','psprism_arm11_enter(cpu.gpr,entry,&ram,&budget)');(a.out/'engine.cpp').write_text(s)
s=(a.bridge/'current.cpp').read_text();s='#include "pack_entries.hpp"\n#include "psp_ge_pack_v445.hpp"\n'+s
z='inline std::uint64_t native_slices{},imports{},outside{},entries{},helpers{},errors{};';s=once(s,z,z+'\ninline std::uint64_t pack_attempts{},pack_accepted{},pack_refused{};')
cases=[]
for i,(_,templ,_)in enumerate(rows):cases.append(f'case {i}:accepted=psp::v445::pack<{templ}>(ctx,fast,[&](std::uint32_t addr,std::uint32_t old){{return m.aot_load_word_right(addr,old);}});break;')
z='void dispatch(psprecomp::Runtime&rt,psprecomp::AllegrexContext&ctx){';y='''bool pack_callback(void*opaque,std::uint32_t pc,std::uint32_t*gpr){
 auto&m=*static_cast<psprecomp::GuestMemory*>(opaque);const auto fast=m.aot_fast_view();
 struct PackContext{std::uint32_t*gpr;}ctx{gpr};bool accepted=false;++pack_attempts;
 switch(prism12::pack_index(pc)){'''+''.join(cases)+'''}
 if(accepted)++pack_accepted;else ++pack_refused;return accepted;}
'''+z;s=once(s,z,y)
z='w.opaque=&m;w.read=read;w.write=write;';s=once(s,z,z+'w.pack=pack_callback;')
s=once(s,'+std::to_string(errors);','+std::to_string(errors)+" pack_attempts="+std::to_string(pack_attempts)+" pack_accepted="+std::to_string(pack_accepted)+" pack_refused="+std::to_string(pack_refused);');(a.out/'current.cpp').write_text(s)
print(json.dumps({'proven_existing_pack_entry_count':len(rows),'entry_pc_metadata':[hex(x[0])for x in rows],'original_tail_pc':hex(rows[0][2]),'all_branch_and_indirect_entries_intercepted':True,'guard_refusal_original_native_resume':True,'uses_existing_v445_helper_not_new_gameplay':True,'pack_callback_inside_native_engine_no_outer_state_copy':True,'not_runtime_validated':True},indent=2))
