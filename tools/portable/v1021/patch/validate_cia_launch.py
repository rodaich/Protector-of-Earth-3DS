#!/usr/bin/env python3
"""Verify the private installed-title launch metadata at build time."""
import argparse,hashlib,json
from pathlib import Path
def u32(b,o):return int.from_bytes(b[o:o+4],"little")
def u64(b,o):return int.from_bytes(b[o:o+8],"little")
def align(x):return (x+0x3f)&~0x3f
def verify(data,expected_stack=0x100000):
    if len(data)<0x2020 or u32(data,0)!=0x2020:raise ValueError("bad CIA header")
    off=align(0x2020)
    for pos in (8,12,16):off=align(off+u32(data,pos))
    n=u64(data,24)
    if n<0xa00 or off+n>len(data):raise ValueError("bad content bounds")
    c=data[off:off+n]
    if c[0x100:0x104]!=b"NCCH" or u32(c,0x104)*0x200!=n or u32(c,0x180)!=0x400:raise ValueError("bad NCCH/exheader")
    if hashlib.sha256(c[0x200:0x600]).digest()!=c[0x160:0x180]:raise ValueError("bad exheader hash")
    if int.from_bytes(c[0x118:0x120],"little")!=0x000400000B10B200:raise ValueError("wrong program ID")
    if (c[0x40d]&0xf,c[0x80d]&0xf)!=(1,1):raise ValueError("New3DS retail 124MB mode missing")
    if (c[0x40c]&3,c[0x80c]&3)!=(3,3):raise ValueError("804MHz/L2 flags missing")
    if u32(c,0x21c)!=expected_stack:raise ValueError("CIA main stack does not match 1MiB executable stack")
    exo=u32(c,0x1a0)*0x200;exs=u32(c,0x1a4)*0x200
    if exo<0xa00 or exs<0x200 or exo+exs>len(c):raise ValueError("bad ExeFS bounds")
    ex=c[exo:exo+exs];icon=None
    for i in range(10):
        e=ex[i*16:i*16+16]
        name=e[:8].split(b"\0")[0];start=0x200+u32(e,8);size=u32(e,12)
        if name==b"icon":
            if start+size>len(ex):raise ValueError("invalid icon entry")
            icon=ex[start:start+size]
    if not icon or len(icon)!=0x36c0 or icon[:4]!=b"SMDH" or not(u32(icon,0x2028)&(1<<12)):raise ValueError("New3DS-only icon flag missing")
    return {"retail_mode_mib":124,"stack_bytes":expected_stack,"cpu_mhz":804,"l2":True,"new3ds_only":True,"exheader_sha256":hashlib.sha256(c[0x200:0x600]).hexdigest(),"physical_launch_proven":False}
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("cia",type=Path);a=p.parse_args();print(json.dumps(verify(a.cia.read_bytes()),indent=2))
