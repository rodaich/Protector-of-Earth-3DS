#!/usr/bin/env python3
"""Independent interpreter of emitted ARMv6 scalar operations, with full register/memory state checks."""
import random,re
from patch_ins import lower,FIXED
MASK=0xffffffff
def execute(code,g):
    regs={name:g[k] for k,name in FIXED.items()};regs.update(r1=0xacecaabb,ip=0x98765432)
    mem=list(g)
    for x in code:
        op,*p=re.split('[ ,]+',x)
        if op in ('ldr','str'):
            r=p[0];i=int(p[2][1:-1])//4
            if op=='ldr':regs[r]=mem[i]
            else:mem[i]=regs[r]
            continue
        def value(z):return int(z[1:]) if z.startswith('#') else regs[z]
        d=p[0];a=value(p[1])
        if op=='mov':v=a
        else:
            b=value(p[2]);v={'lsl':lambda:a<<b,'lsr':lambda:a>>b,'bic':lambda:a&~b,'orr':lambda:a|b}[op]()
        regs[d]=v&MASK
    for k,r in FIXED.items():mem[k]=regs[r]
    return mem
def main():
    rng=random.Random(24);n=0
    for pos in range(32):
        for msb in range(pos,32):
            for rs,rt in [(0,0),(0,4),(4,0),(4,4),(4,29),(29,31),(31,29),(9,9),(9,4),(4,9),(11,16)]:
                code=lower(rs,rt,pos,msb)
                for _ in range(24):
                    g=[0]+[rng.getrandbits(32) for _ in range(31)]
                    m=((1<<(msb-pos+1))-1)<<pos
                    want=g[:]
                    if rt:want[rt]=((g[rt]&~m)|((g[rs]<<pos)&m))&MASK
                    assert execute(code,g)==want,(rs,rt,pos,msb,code)
                    n+=1
    print(f'{n} exact complete GPR cases; all 528 legal position/width pairs, zero, alias and fixed registers')
if __name__=='__main__':main()
