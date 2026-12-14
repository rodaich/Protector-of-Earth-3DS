#!/usr/bin/env python3
"""Pack private local V39 prepared geometry captures; never includes a game."""
import argparse
import os
import struct
import tempfile
from pathlib import Path
from psp_native_textures import checksum
HEADER=72
RECORD=struct.Struct("<8I")
LIMIT=2<<20
# Leave ordinary heap space for the sorted lookup metadata.
OUTPUT_LIMIT=LIMIT-(160<<10)
MAX_RECORDS=4096

def build_geometry_pack(capture,output,digest=None):
    capture,output=Path(capture),Path(output)
    if capture.stat().st_size>LIMIT: raise ValueError("geometry capture too large")
    data=capture.read_bytes()
    if len(data)<HEADER or data[:8]!=b"P3GRAW39": raise ValueError("not a V39 capture")
    boot=data[8:72].decode("ascii")
    if len(boot)!=64 or any(c not in "0123456789abcdef" for c in boot) or (digest is not None and boot!=digest):
        raise ValueError("geometry capture BOOT digest mismatch")
    records={}
    at=HEADER
    seen=0
    while at<len(data):
        if len(data)-at<RECORD.size or seen>=MAX_RECORDS: raise ValueError("truncated or oversized records")
        a,v,n,m,r,s,h,ch=RECORD.unpack_from(data,at)
        begin=at+RECORD.size
        end=begin+r+n*s
        if not (0<n<=256 and 0<r<=16384 and s in (36,68) and end<=len(data)):
            raise ValueError("invalid geometry sizes")
        raw=data[begin:begin+r]; native=data[begin+r:end]
        if checksum(raw)!=h or checksum(native)!=ch: raise ValueError("corrupt geometry payload")
        key=(a,v,n,m,r,s,raw)
        old=records.get(key)
        if old is not None and old!=native: raise ValueError("inconsistent conversion for exact source")
        records[key]=native
        seen+=1;at=end
    # Large blocks save the most decode work; stop before the runtime budget.
    chosen=[]; total=HEADER
    for key,native in sorted(records.items(),key=lambda x:(-len(x[1]),x[0])):
        raw=key[-1]; size=RECORD.size+len(raw)+len(native)
        if total+size<=OUTPUT_LIMIT:
            chosen.append((key,native));total+=size
    if not chosen: raise ValueError("capture has no usable geometry")
    output.parent.mkdir(parents=True,exist_ok=True)
    tmp=None
    try:
        with tempfile.NamedTemporaryFile(dir=output.parent,delete=False) as f:
            tmp=Path(f.name);f.write(b"P3GNAT39"+boot.encode("ascii"))
            for key,native in sorted(chosen):
                raw=key[-1];f.write(RECORD.pack(*key[:-1],checksum(raw),checksum(native)));f.write(raw);f.write(native)
        os.replace(tmp,output)
    finally:
        if tmp is not None and tmp.exists():tmp.unlink()
    return {"entries":len(chosen),"bytes":total,"captured":seen}
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("capture",type=Path);p.add_argument("output",type=Path);p.add_argument("--digest");a=p.parse_args()
    print(build_geometry_pack(a.capture,a.output,a.digest))
