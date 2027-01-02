#!/usr/bin/env python3
"""Native PICA lighting: skip a provably black specular term, preserve add-zero."""
import argparse,hashlib
from pathlib import Path
PIN="c45a9751e8375e9a6e87c9a3cca25ba31a49742ffba2c22840801d6d99016faf"
def rewrite(data:bytes)->bytes:
    s=data.decode().replace("\r\n","\n")
    if hashlib.sha256(s.encode()).hexdigest()!=PIN:raise SystemExit("CGX07 refuses unknown CGX06 shader")
    a=s.index("\t; specular (when N.L >= 0):")
    z=s.index("\n.end",a)
    original=s[a:z]
    assert original.endswith("\tmad r9, r11, r7, r9") and s.count(original)==1
    # Original GPU renderer uploads lspe.r/g/b from 8-bit unsigned PSP
    # register colors /255, or exact zero for non-specular light modes.
    # A sum of squares in this domain is zero iff all three components
    # were zero. The original contribution then equals add +0 on PICA,
    # including its specified zero-times-any-value rule.
    replacement="""	; CGX07: zero specular light color cannot contribute.
	mov r15, lspe[a0.x]
	dp3 r15, r15, r15
	cmp zeros, eq, eq, r15
	ifc cmp.x
		add r9, zeros, r9
	.else
"""+ "\n".join("\t"+line for line in original.splitlines())+"\n\t.end"
    return (s[:a]+replacement+s[z:]).encode()
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("input",type=Path);p.add_argument("output",type=Path);a=p.parse_args()
    a.output.write_bytes(rewrite(a.input.read_bytes()));print(hashlib.sha256(a.output.read_bytes()).hexdigest())
