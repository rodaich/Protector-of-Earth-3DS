#!/usr/bin/env python3
"""Interpret actual emitted ARM scalar branch sequence, independently verify
full guest register writes, pre-delay flags, taken/fallthrough and budget."""
import random,re
from patch_delay import emit
FIXED={29:'r4',31:'r5',4:'r6'}
M=0xffffffff
def emulate(text,g,budget):
    lines=text.splitlines();labels={x[:-1]:i for i,x in enumerate(lines)if x.endswith(':')}
    regs={v:g[k]for k,v in FIXED.items()};regs.update(r1=0,ip=0,r3=budget)
    mem=g[:];z=False;c=True;ip=1;end=None
    while ip<len(lines):
        line=lines[ip];ip+=1
        if line.endswith(':'):continue
        op,*p=re.split('[ ,]+',line)
        def val(v):return int(v[1:],0) if v.startswith('#')else regs[v]
        if op=='subs':
            a,b=val(p[1]),val(p[2]);regs[p[0]]=(a-b)&M;c=a>=b;z=a==b
        elif op=='cmp':z=val(p[0])==val(p[1]);c=val(p[0])>=val(p[1])
        elif op in ('b','beq','bne','blo'):
            take=op=='b' or op=='beq'and z or op=='bne'and not z or op=='blo'and not c
            if not take:continue
            if p[0]=='.Lexit':end=regs['r1'];break
            if p[0].startswith('.Lpc'):end=int(p[0][4:]);break
            ip=labels[p[0]]+1
        elif op=='ldr' and p[1]=='[pc]':
            assert lines[ip]=='b .Lexit' and lines[ip+1].startswith('.word ');regs[p[0]]=int(lines[ip+1].split()[1])
        elif op in ('ldr','str'):
            idx=int(p[2][1:-1])//4
            if op=='ldr':regs[p[0]]=mem[idx]
            else:mem[idx]=regs[p[0]]
        elif op=='mov':regs[p[0]]=val(p[1])&M
        elif op in ('lsl','lsr','bic','orr'):
            a,b=val(p[1]),val(p[2]);regs[p[0]]={'lsl':lambda:a<<b,'lsr':lambda:a>>b,'bic':lambda:a&~b,'orr':lambda:a|b}[op]()&M
        else:raise AssertionError(line)
    for k,v in FIXED.items():mem[k]=regs[v]
    return end,regsz(regs),mem
def regsz(r):return r['r3']
r=random.Random(31);pc=0x100;target=0x140
for i in range(150000):
 g=[0]+[r.getrandbits(32)for _ in range(31)]
 rs,rt,ds,dt=(r.randrange(32) for _ in range(4));pos=r.randrange(32);msb=r.randrange(pos,32);ne=r.randrange(2);budget=r.choice([0,1,2,4096])
 if i%3==0 and rs:g[rs]=g[rt]
 # Explicitly exercise delay writing one of the compared registers.
 if i%4==0:dt=rs
 w=((4+ne)<<26)|(rs<<21)|(rt<<16)|15;v=(31<<26)|(ds<<21)|(dt<<16)|(msb<<11)|(pos<<6)|4
 want=g[:];dest=pc|0x40000000
 if budget:
    dest=target if ((g[rs]==g[rt])!=bool(ne))else pc+8
    mask=((1<<(msb-pos+1))-1)<<pos
    if dt:want[dt]=(want[dt]&~mask)|((want[ds]<<pos)&mask)
 got=emulate(emit(pc,target,w,v),g,budget)
 assert got==(dest,max(0,budget-1),want),(i,got,dest,want)
print('150000 exact emitted-ARM branch+delay, full GPR, condition-before-delay and budget cases')
