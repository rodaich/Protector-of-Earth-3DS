#!/usr/bin/env python3
"""Isolated CGX13 bulk VRAM original-loop source patch; unchanged baseline graph."""
import argparse,json,struct
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('unit',type=Path);p.add_argument('main',type=Path);p.add_argument('gpu_cpp',type=Path);p.add_argument('gpu_hpp',type=Path);p.add_argument('words',type=Path);p.add_argument('out',type=Path);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
def once(s,x,y):assert s.count(x)==1,x;return s.replace(x,y)
# Independently validate exact original function instructions before hooking.
words=dict(struct.iter_unpack('<II',a.words.read_bytes()));start,end=0x088D074C,0x088D0780
# Minimal opcode/reg semantic check for entry, loop, return tail. No original bodies emitted in public source.
assert all(pc in words for pc in range(start,end,4))
def dec(pc):
 w=words[pc];return (w>>26,(w>>21)&31,(w>>16)&31,(w>>11)&31,w&63,w&65535)
# original SB r5 to [r8] within loop; branch on prior counter; r7 decrements, r8 increments.
assert dec(0x088D0764)[:3]==(0x28,8,5) and dec(0x088D0764)[5]==0
assert dec(0x088D0768)[:3]==(9,6,7) and dec(0x088D0768)[5]==65535
assert dec(0x088D076C)[:3]==(9,8,8) and dec(0x088D076C)[5]==1
assert dec(0x088D0770)[:3]==(5,9,0) and dec(0x088D0770)[5]==65531
# Verify all 13 original instruction semantics, including both delay slots.
expected=[('r',6,0,9,37),('i',9,6,7,65535),('r',4,0,8,37),('i',4,9,0,7),('r',7,0,6,37),('r',7,0,9,37),('i',40,8,5,0),('i',9,6,7,65535),('i',9,8,8,1),('i',5,9,0,65531),('r',7,0,6,37),('r',31,0,0,8),('r',4,0,2,37)]
for pc,e in zip(range(start,end,4),expected):
 op,rs,rt,rd,fn,imm=dec(pc)
 assert (('r',rs,rt,rd,fn) if op==0 else ('i',op,rs,rt,imm))==e

# Also verify the complete independent original RAM byte-copy routine (16 instructions).
copy_expected=[('r',4,0,7,37),('r',4,0,2,37),('r',6,0,8,37),('i',9,6,4,65535),('i',4,8,0,9),('r',4,0,6,37),('i',32,5,8,0),('i',9,5,5,1),('i',40,7,8,0),('r',4,0,8,37),('i',9,6,4,65535),('i',9,7,7,1),('i',5,8,0,65529),('r',4,0,6,37),('r',31,0,0,8),('r',0,0,0,0)]
for pc,e in zip(range(0x088D0678,0x088D06B8,4),copy_expected):
 op,rs,rt,rd,fn,imm=dec(pc);assert (('r',rs,rt,rd,fn) if op==0 else ('i',op,rs,rt,imm))==e
s=a.unit.read_text();s='#include "bulk_ram.hpp"\n#include "bulk_vram.hpp"\n'+s
x='L_088D0678:\n    ctx.gpr[7] = (ctx.gpr[4] | 0u);';s=once(s,x,'L_088D0678:\n    if(psp::v14bulk::try_copy(ctx,rt.memory())) goto L_088D06B0;\n    ctx.gpr[7] = (ctx.gpr[4] | 0u);')
assert s.count('L_088D06B0:\n    jump_target = ctx.gpr[31];')==1
# Require exact original generated control shape and preserved common return tail.
x='L_088D074C:\n    ctx.gpr[9] = (ctx.gpr[6] | 0u);';s=once(s,x,'L_088D074C:\n    if(psp::v13bulk::try_fill(ctx,rt.memory())) goto L_088D0778;\n    ctx.gpr[9] = (ctx.gpr[6] | 0u);')
assert s.count('L_088D0778:\n    jump_target = ctx.gpr[31];\n    ctx.gpr[2] = (ctx.gpr[4] | 0u);')==1
(a.out/'generated_unit_0051.cpp').write_text(s)
s=a.gpu_hpp.read_text();x='    void note_cpu_write(std::uint32_t address, std::size_t bytes);';s=once(s,x,x+'\n    void note_cpu_write_run(std::uint32_t address,std::size_t count);');(a.out/'gpu_renderer.hpp').write_text(s)
s='#include "target_run.hpp"\n'+a.gpu_cpp.read_text();x='void GpuRenderer::note_cpu_write(std::uint32_t address, std::size_t) {\n    if (Target *t = target_containing(psprecomp::GuestMemory::canonical(address))) t->cpu_seq = ++seq_;\n}';s=once(s,x,x+'''\nvoid GpuRenderer::note_cpu_write_run(std::uint32_t address,std::size_t count) {
    psp::v13bulk::target_run(targets_,seq_,psprecomp::GuestMemory::canonical(address),count,
        [](const Target&t){return std::uint64_t(kTargetSize)*272u*(t.format==3?4u:2u);},
        [](Target&t,std::uint64_t seq){t.cpu_seq=seq;});
}\n''');(a.out/'gpu_renderer.cpp').write_text(s)
s='#include "bulk_ram.hpp"\n#include "bulk_vram.hpp"\n'+a.main.read_text();x='                gpu30->note_cpu_write(address,bytes);\n            };';s=once(s,x,x+'''\n            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/cgx13-vram-fill.flag","rb")){
                psp::v13bulk::configured=psp::v13bulk::enabled=std::fgetc(f)=='P';std::fclose(f);
            }
            if(FILE* f=std::fopen(PSP_REPORT_ROOT "/cgx14-ram-copy.flag","rb")){
                psp::v14bulk::configured=psp::v14bulk::enabled=std::fgetc(f)=='P';std::fclose(f);
            }
            if(psp::v13bulk::enabled)psp::v13bulk::run_observer=[gpu30
#ifdef PSP_V119_SNAPSHOT_WORKER
                ,snapshot117
#endif
            ](std::uint32_t address,std::size_t count){
#ifdef PSP_V119_SNAPSHOT_WORKER
                if(snapshot117&&snapshot117->async_active())snapshot117->drain_for_vram_write();
#endif
                gpu30->note_cpu_write_run(address,count);
            };
''');x='            runtime.memory().vram_write_observer={};';s=once(s,x,'            psp::v13bulk::run_observer={};psp::v13bulk::enabled=false;psp::v14bulk::enabled=false;\n'+x)
x='        write_boot_report("runtime-stopped", runtime.stop_reason().c_str(), &ge_context);';s=once(s,x,x+'\n        write_boot_report("cgx13-vram-fill",psp::v13bulk::report().c_str());\n        write_boot_report("cgx14-ram-copy",psp::v14bulk::report().c_str());');(a.out/'main.cpp').write_text(s)
print(json.dumps({'actual_original_fill_entry':hex(start),'original_tail_retained':True,'original_instructions_verified':29,'independent_ram_copy_entry':hex(0x088D0678),'original_body_verified':True,'new_observer_exact_first_target_precedence':True,'not_runtime_validated':True},indent=2))
