#!/usr/bin/env python3
"""GPL-3.0-or-later: guarded native VMUL.Q broadcast and VMIDT.Q.
Apply to owner-local actual native assembly only. Retain all original
entry stubs and complete checked fallbacks for other prefixes/nonfinite.
"""
import argparse,collections,json,re,struct
from pathlib import Path
def vindex(reg,lane):
    m=(reg>>2)&7;c=reg&3;r=(reg>>5)&2
    return m*4+((r+lane)&3)+c*32 if reg&32 else m*4+c+((r+lane)&3)*32
def midx(reg,j,i):
    m=(reg>>2)&7;c=reg&3;r=(reg>>5)&2
    return m*4+((r+i)&3)+((c+j)&3)*32 if reg&32 else m*4+((c+j)&3)+((r+i)&3)*32
def off(i):return 268+4*i
def finite(s,slow):
    return f'vmov r1,{s}\nlsl r1,r1,#1\nlsr r1,r1,#24\ncmp r1,#255\nbeq {slow}\n'
def patch(s,w):
    d=collections.Counter()
    for pc,v in w.items():
        op=v>>26;size=1+((v>>7)&1)+2*((v>>15)&1)
        if op==60 and (v>>21)&31==28 and (v>>16)&31==3 and size==4:
            d['matrix_sites']+=1
            old=f'.Lpc{pc}:\nldr r1,[pc]\nb .Lexit\n.word {pc}\n.Lpc{pc+4}:\n'
            if s.count(old)!=1:continue
            vd=v&127;slow=f'.Lprism29_mfallback{pc}'
            fast=f'.Lpc{pc}:\nldr r1,[r0,#780]\ntst r1,#0xf00\nbne {slow}\ntst r1,#0xf0000\nbne {slow}\nldr r1,[r0,#788]\ntst r1,#0xf00\nbne {slow}\nmov ip,#0\nmov r1,#0x3f800000\n'
            for j in range(4):
                for i in range(4):fast+=f'str {"r1" if i==j else "ip"},[r0,#{off(midx(vd,j,i))}]\n'
            fast+='mov r1,#228\nstr r1,[r0,#780]\nstr r1,[r0,#784]\nstr ip,[r0,#788]\n'
            fast+=f'b .Lpc{pc+4}\n{slow}:\nldr r1,[pc]\nb .Lexit\n.word {pc}\n.Lpc{pc+4}:\n'
            s=s.replace(old,fast,1);d['matrix_patched']+=1
        elif op==25 and (v>>23)&7==0 and size==4:
            if not any((x:=w.get(pc-4*k,0))>>26==55 and ((x>>24)&3)==1 and x&0xfffff==0 for k in (1,2)):continue
            d['vmul_broadcast_sites']+=1
            g=f'.Lpc{pc}:\nldr r1,[r0,#780]\ncmp r1,#228\nldreq ip,[r0,#784]\ncmpeq ip,#228\nldreq ip,[r0,#788]\ncmpeq ip,#0\nbne .Lslow{pc}\n'
            vs=(v>>8)&127;vt=(v>>16)&127;vd=v&127
            body=''.join(f'vldr s{k},[r0,#{off(vindex(vs,k))}]\nvldr s4,[r0,#{off(vindex(vt,k))}]\nvmul.f32 s{k},s{k},s4\n' for k in range(4))
            body+=''.join(f'vstr s{k},[r0,#{off(vindex(vd,k))}]\n' for k in range(4))
            if s.count(g+body)!=1:continue
            legacy=f'.Lprism29_vlegacy{pc}';slow=f'.Lslow{pc}'
            fast=f'.Lpc{pc}:\nldr r1,[r0,#784]\ncmp r1,#0\nbne {legacy}\nldr r1,[r0,#780]\ncmp r1,#228\nbne {slow}\nldr r1,[r0,#788]\ncmp r1,#0\nbne {slow}\n'
            fast+=f'vldr s4,[r0,#{off(vindex(vt,0))}]\n'
            for k in range(4):fast+=f'vldr s{k},[r0,#{off(vindex(vs,k))}]\n'
            for k in range(5):fast+=finite(f's{k}',slow)
            for k in range(4):fast+=f'vmul.f32 s{k},s{k},s4\n'
            for k in range(4):fast+=f'vstr s{k},[r0,#{off(vindex(vd,k))}]\n'
            fast+=f'mov r1,#228\nstr r1,[r0,#784]\nb .Lpc{pc+4}\n{legacy}:\n'
            s=s.replace(g+body,fast+g.split('\n',1)[1]+body,1);d['vmul_broadcast_patched']+=1
    assert d['matrix_patched']==d['matrix_sites']>0 and d['vmul_broadcast_patched']>0,d
    return s,dict(d)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('native',type=Path);p.add_argument('words',type=Path);p.add_argument('out',type=Path);p.add_argument('--proof',type=Path,required=True);a=p.parse_args()
    s,d=patch(a.native.read_text(),dict(struct.iter_unpack('<II',a.words.read_bytes())))
    a.out.write_text(s);a.proof.write_text(json.dumps({'counts':d,'exact_old_identity_path_retained':True,'finite_guard_before_any_math':True,'all_original_nonidentity_fallbacks_retained':True,'actual_gameplay_validated':False},indent=2)+'\n')
