#!/usr/bin/env python3
"""GPL-3.0-or-later. Direct BEQ/BNE with exact nontrapping INS delay slot.
Preserve branch-before-delay decision, existing branch budget and original
standalone delay entry. Only exact original native exit stubs are changed."""
import argparse,collections,json,struct,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'ins24'))
from patch_ins import get,lower
def emit(pc,target,w,v,delay=None):
    rs=(w>>21)&31;rt=(w>>16)&31
    if delay is None:delay=lower((v>>21)&31,(v>>16)&31,(v>>6)&31,(v>>11)&31)
    cap=f'.Lprism31_budget{pc}';cond='eq'if w>>26==4 else 'ne'
    code=f'.Lpc{pc}:\nsubs r3,r3,#1\nblo {cap}\n'
    code+=''.join(x+'\n'for x in get(rs,'r1'))
    if rt:code+=''.join(x+'\n' for x in get(rt,'ip'))+'cmp r1,ip\n'
    else:code+='cmp r1,#0\n'
    # Delay operations never modify CPSR flags. Both paths execute once.
    code+=''.join(x+'\n' for x in delay)
    code+=f'b{cond} .Lpc{target}\nb .Lpc{pc+8}\n{cap}:\nmov r3,#0\nldr r1,[pc]\nb .Lexit\n.word {pc|0x40000000}\n.Lpc{pc+4}:\n'
    return code

def patch(s,words):
    d=collections.Counter()
    for pc,w in words.items():
        v=words.get(pc+4,0)
        if w>>26 not in (4,5) or v>>26!=31 or v&63!=4:continue
        delta=w&65535;target=(pc+4+4*(delta-65536 if delta>=32768 else delta))&0xffffffff
        if target not in words or pc+8 not in words:continue
        rs=(w>>21)&31;rt=(w>>16)&31
        ds=(v>>21)&31;dt=(v>>16)&31;pos=(v>>6)&31;msb=(v>>11)&31
        if msb<pos:continue
        delay=lower(ds,dt,pos,msb)
        assert all(x.split()[0]in ('mov','ldr','str','lsl','lsr','bic','orr') for x in delay)
        old=f'.Lpc{pc}:\nldr r1,[pc]\nb .Lexit\n.word {pc}\n.Lpc{pc+4}:\n'
        d['eligible']+=1
        if s.count(old)!=1:continue
        code=emit(pc,target,w,v,delay)
        s=s.replace(old,code,1);d['patched']+=1
    assert d['patched']==d['eligible']>0,d
    return s,dict(d)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('native',type=Path);p.add_argument('words',type=Path);p.add_argument('out',type=Path);p.add_argument('--proof',type=Path,required=True);a=p.parse_args();s,d=patch(a.native.read_text(),dict(struct.iter_unpack('<II',a.words.read_bytes())));a.out.write_text(s);a.proof.write_text(json.dumps({'counts':d,'original_standalone_delay_entry_unchanged':True,'condition_pre_delay':True,'existing_branch_budget_fallback':True,'actual_gameplay_validated':False},indent=2)+'\n')
