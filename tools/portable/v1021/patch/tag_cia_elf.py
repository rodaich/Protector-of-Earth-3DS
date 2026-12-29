#!/usr/bin/env python3
"""Tag the disposable CIA-only input ELF; never mutate the ELF used by 3DSX.
No third-party dependency. Require exactly one writable ARM ELF32 symbol
with the expected initial value and an actual file-backed load segment.
"""
from pathlib import Path
import struct
SYMBOL=b"psp_cia_launch_policy_v1021"
HBL=0x1021CA10
CIA=0x1021CA11
def tagged(data:bytes)->bytes:
    if len(data)<52 or data[:7]!=b"\x7fELF\x01\x01\x01":raise ValueError("expected ARM ELF32 LE")
    u16=lambda off:struct.unpack_from("<H",data,off)[0]
    u32=lambda off:struct.unpack_from("<I",data,off)[0]
    if u16(16)!=2 or u16(18)!=40:raise ValueError("expected ARM executable")
    phoff,shoff=u32(28),u32(32);phsize,phnum,shsize,shnum=u16(42),u16(44),u16(46),u16(48)
    if shsize!=40 or not shnum or shoff+shsize*shnum>len(data):raise ValueError("ELF section table invalid")
    if phsize!=32 or not phnum or phoff+phsize*phnum>len(data):raise ValueError("ELF program table invalid")
    sections=[struct.unpack_from("<10I",data,shoff+i*40) for i in range(shnum)]
    def contents(s):
        off,size=s[4],s[5]
        if off+size>len(data):raise ValueError("ELF section out of bounds")
        return data[off:off+size]
    hits=[]
    for sym in sections:
        if sym[1]!=2:continue # SHT_SYMTAB only
        if sym[9]!=16 or sym[5]%16 or sym[6]>=shnum or sections[sym[6]][1]!=3:raise ValueError("ELF symbol table invalid")
        strings=contents(sections[sym[6]])
        raw=contents(sym)
        for off in range(0,len(raw),16):
            name,value,size,info,other,ndx=struct.unpack_from("<IIIBBH",raw,off)
            if name>=len(strings):raise ValueError("ELF symbol name invalid")
            end=strings.find(b"\0",name)
            if end<0:raise ValueError("ELF symbol string unterminated")
            if strings[name:end]!=SYMBOL:continue
            if size!=4 or (info&15)!=1 or not 0<ndx<shnum:raise ValueError("CIA policy symbol is not a 32-bit data object")
            sec=sections[ndx]
            if (sec[2]&3)!=3 or sec[1]==8 or value<sec[3] or value-sec[3]+4>sec[5]:raise ValueError("CIA policy not file-backed writable data")
            at=sec[4]+value-sec[3]
            if at%4 or at+4>len(data):raise ValueError("CIA policy data out of bounds")
            load_ok=False
            for i in range(phnum):
                typ,po,va,pa,fs,ms,flags,align=struct.unpack_from("<8I",data,phoff+i*32)
                if typ==1 and flags&2 and po<=at and at+4<=po+fs and va<=value and value+4<=va+ms and va+at-po==value:load_ok=True
            if not load_ok:raise ValueError("CIA policy not in writable PT_LOAD")
            hits.append(at)
    if len(hits)!=1:raise ValueError(f"CIA policy symbol count {len(hits)}")
    at=hits[0]
    if struct.unpack_from("<I",data,at)[0]!=HBL:raise ValueError("CIA policy default word unexpected")
    out=bytearray(data);struct.pack_into("<I",out,at,CIA)
    return bytes(out)
def tag_file(source:Path,dest:Path):
    if source.resolve()==dest.resolve():raise ValueError("Must not overwrite 3DSX ELF")
    original=source.read_bytes();patched=tagged(original)
    if len(patched)!=len(original) or sum(a!=b for a,b in zip(original,patched))!=1:raise ValueError("Non-policy ELF bytes differ")
    dest.write_bytes(patched)
