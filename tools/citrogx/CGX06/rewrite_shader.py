#!/usr/bin/env python3
"""Move provably dead lighting work out of the unlit vertex path.
Only accepts the reviewed V511 shader source; no game data."""
from pathlib import Path
import argparse, hashlib
PIN="0df7a22ce5c144b78d418899ee02ef29eaa2fd9f25a32ec3ac69022a1c124c92"

def rewrite(data:bytes)->bytes:
    s=data.decode().replace("\r\n","\n")
    if hashlib.sha256(s.encode()).hexdigest()!=PIN:
        raise SystemExit("CGX06 refuses unreviewed V511 shader")
    def one(old,new):
        nonlocal s
        if s.count(old)!=1: raise SystemExit("CGX06 ambiguous shader anchor: "+old[:80])
        s=s.replace(old,new,1)
    normal="\tmul r1.xyz, raw_scale496.yyyy, innrm.xyz\n\tmov r1.w, zeros\n"
    one(normal,"")
    # UV uses r10, while skin blend leaves matrix rows in r10/11/12. Move
    # independent UV output after lighting so the rows remain live on the
    # lit+skinned path. UV reads only input texcoord and fixed uniforms.
    uv0=s.index("\tifu raw_uv_bytes511\n")
    uv1=s.index("\tmov outtc0, r10\n",uv0)+len("\tmov outtc0, r10\n")
    uv=s[uv0:uv1]
    one(uv,"")
    one("\tmov outclr, r3\n\tend\n","\tmov outclr, r3\n\n"+uv+"\tend\n")
    oldskin="\tdp3 r14.x, r10, r1\n\tdp3 r14.y, r11, r1\n\tdp3 r14.z, r12, r1\n\tmov r0.xyz, r13.xyz\n\tmov r0.w, ones\n\tmov r1.xyz, r14.xyz\n\tmov r1.w, zeros\n"
    one(oldskin,"\tmov r0.xyz, r13.xyz\n\tmov r0.w, ones\n")
    one(".proc do_light\n", """.proc do_light
	; CGX06: normals are dead on the unlit path; compute them only here.
	; The position-only skin call left its matrix rows in r10..r12.
	mul r1.xyz, raw_scale496.yyyy, innrm.xyz
	mov r1.w, zeros
	ifu skin
		dp3 r14.x, r10, r1
		dp3 r14.y, r11, r1
		dp3 r14.z, r12, r1
		mov r1.xyz, r14.xyz
	.end
""")
    # Verify precisely the operations that may still read r1 and that UV
    # is after lighting. No changes to skin blend, world/projection,
    # lighting arithmetic, material uniforms, or position/color outputs.
    assert s.count("mul r1.xyz, raw_scale496.yyyy, innrm.xyz")==1
    assert s.index("call do_light")<s.index("ifu raw_uv_bytes511")
    assert s.index("mov r0.xyz, r13.xyz")<s.index(".proc do_light")
    return s.encode()

if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("input",type=Path);p.add_argument("output",type=Path);a=p.parse_args()
    a.output.write_bytes(rewrite(a.input.read_bytes()))
    print("CGX06 generated",hashlib.sha256(a.output.read_bytes()).hexdigest())
