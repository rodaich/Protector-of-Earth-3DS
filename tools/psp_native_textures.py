#!/usr/bin/env python3
"""Convert local GE RGBA captures into exact native PICA200 texture data.
No ISO-specific parser or commercial content shipped. Raw captures stay local.
"""
import argparse
import os
from pathlib import Path
import struct
import tempfile

MAX_ENTRIES = 2048
MAX_CAPTURE = 64 << 20
MAX_FILE = 128 << 20
RAW_HEADER = struct.Struct("<9QII")
ENTRY = struct.Struct("<9QIII")

def checksum(data):
    h = 2166136261
    for v in data:
        h = ((h ^ v) * 16777619) & 0xffffffff
    return h

def valid(k):
    return (k[1] <= 10 and k[2] <= 3 and k[3] <= 1 and
            all(0 < n <= 512 and not (n & (n-1)) for n in k[4:6]) and
            k[6] <= 65535 and (k[1] >= 4 or not (k[7] or k[8])))

def native_format(k):
    f = k[1] if k[1] <= 2 else k[2] if k[1] <= 7 else 3
    return (3, 2, 4, 0)[f]

def tile(k, rgba):
    if not valid(k) or len(rgba) != k[4]*k[5]*4:
        raise ValueError("invalid texture dimensions or data")
    w, h = k[4:6]
    tw, th = max(8,w),max(8,h)
    fmt = native_format(k)
    bpp = 4 if fmt == 0 else 2
    out = bytearray(tw*th*bpp)
    for y in range(th):
        dy = th-1-y
        for x in range(tw):
            p=4*((y & (h-1))*w+(x & (w-1)))
            r,g,b,a=rgba[p:p+4]
            m=(x&1)|((dy&1)<<1)|((x&2)<<1)|((dy&2)<<2)|((x&4)<<2)|((dy&4)<<3)
            at=(((dy>>3)*(tw>>3)+(x>>3))*64+m)*bpp
            if fmt==0:
                out[at:at+4]=bytes((a,b,g,r))
            else:
                v=((r>>3)<<11)|((g>>2)<<5)|(b>>3) if fmt==3 else (
                    ((r>>3)<<11)|((g>>3)<<6)|((b>>3)<<1)|(a>>7) if fmt==2 else
                    ((r>>4)<<12)|((g>>4)<<8)|((b>>4)<<4)|(a>>4))
                struct.pack_into("<H",out,at,v)
    return out

def read_capture(path):
    if path.stat().st_size > MAX_CAPTURE:
        raise ValueError("capture exceeds limit")
    entries={}
    with path.open("rb") as f:
        if f.read(8)!=b"P3NTRAW1":
            raise ValueError("invalid native texture capture")
        while True:
            b=f.read(RAW_HEADER.size)
            if not b: break
            if len(b)!=RAW_HEADER.size:
                raise ValueError("incomplete capture header; quit normally before copying")
            *key,size,check=RAW_HEADER.unpack(b)
            key=tuple(key)
            if not valid(key) or size!=key[4]*key[5]*4 or key in entries or len(entries)>=MAX_ENTRIES:
                raise ValueError("invalid or duplicate capture entry")
            raw=f.read(size)
            if len(raw)!=size or checksum(raw)!=check:
                raise ValueError("truncated or corrupt capture")
            entries[key]=tile(key,raw)
    return entries

def build_native_pack(capture, output):
    entries=read_capture(capture)
    if not entries: raise ValueError("capture contains no textures")
    offset=12+len(entries)*ENTRY.size
    if offset+sum(map(len,entries.values()))>MAX_FILE:
        raise ValueError("native bank exceeds limit")
    output.parent.mkdir(parents=True,exist_ok=True)
    tmp=None
    try:
        with tempfile.NamedTemporaryFile(dir=output.parent,delete=False) as f:
            tmp=Path(f.name)
            f.write(b"P3NTEX01"+struct.pack("<I",len(entries)))
            for key,data in sorted(entries.items()):
                f.write(ENTRY.pack(*key,offset,len(data),checksum(data)))
                offset+=len(data)
            for _,data in sorted(entries.items()): f.write(data)
        os.replace(tmp,output)
    finally:
        if tmp and tmp.exists(): tmp.unlink()
    return {"entries":len(entries),"bytes":output.stat().st_size}

if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("capture",type=Path);p.add_argument("output",type=Path)
    a=p.parse_args()
    print(build_native_pack(a.capture,a.output))
