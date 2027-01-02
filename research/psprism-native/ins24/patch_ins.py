#!/usr/bin/env python3
"""GPL-3.0-or-later. Add direct ARMv6K Allegrex INS lowering at certified existing exits.
Only standalone instruction entry stubs are replaced. Delay-slot/other fallbacks are retained.
The relocated original word input and generated native output stay owner-local.
"""
import argparse, collections, json, re, struct
from pathlib import Path
FIXED={29:'r4',31:'r5',4:'r6'}
def get(g,d):
    if g in FIXED:return [] if FIXED[g]==d else [f'mov {d},{FIXED[g]}']
    return [f'ldr {d},[r0,#{4*g}]'] if g else [f'mov {d},#0']
def put(g,s):
    if not g:return []
    if g in FIXED:return [] if FIXED[g]==s else [f'mov {FIXED[g]},{s}']
    return [f'str {s},[r0,#{4*g}]']
def lower(rs,rt,pos,msb):
    if not 0<=pos<=msb<32:raise ValueError('reserved INS')
    if not rt:return []
    width=msb-pos+1
    mask=((1<<width)-1)<<pos
    out=get(rs,'r1')
    if width<32:out += [f'lsl r1,r1,#{32-width}']
    if 32-width-pos:out += [f'lsr r1,r1,#{32-width-pos}']
    if width<32:
        out += get(rt,'ip')
        for i in range(0,32,8):
            part=mask&(255<<i)
            if part:out += [f'bic ip,ip,#{part}']
        out += ['orr r1,ip,r1']
    return out+put(rt,'r1')
def main():
    q=argparse.ArgumentParser();q.add_argument('native',type=Path);q.add_argument('words',type=Path);q.add_argument('out',type=Path);q.add_argument('--proof',type=Path,required=True);a=q.parse_args()
    words=dict(struct.iter_unpack('<II',a.words.read_bytes()))
    s=a.native.read_text();shapes=collections.Counter();eligible=0;patched=0
    for pc,w in words.items():
        if w>>26!=31 or w&63!=4:continue
        rs=(w>>21)&31;rt=(w>>16)&31;pos=(w>>6)&31;msb=(w>>11)&31
        if msb<pos:continue
        eligible+=1
        before=f'.Lpc{pc}:\nldr r1,[pc]\nb .Lexit\n.word {pc}\n.Lpc{pc+4}:\n'
        if s.count(before)!=1:continue
        after=f'.Lpc{pc}:\n'+''.join(x+'\n' for x in lower(rs,rt,pos,msb))+f'.Lpc{pc+4}:\n'
        s=s.replace(before,after);patched+=1;shapes[f'{pos}:{msb-pos+1}']+=1
    assert patched>0 and patched==eligible,(patched,eligible)
    a.out.write_text(s)
    a.proof.write_text(json.dumps({'actual_original_eligible_ins':eligible,'exact_stub_replacements':patched,'position_width_shapes':dict(shapes),'original_delay_slot_helpers_unchanged':True,'non_ins_native_source_unchanged':True,'actual_gameplay_validated':False},indent=2)+'\n')
if __name__=='__main__':main()
