"""Owner-local offline script RECORD index, not a script payload or compiler
claim. Reads only original R4S FileInfo/relocations. Emits exact bounded
record metadata sorted by content hash and offsets, for later authenticated
load-time native dispatch. No original code, assets, or music in the index.
"""
from __future__ import annotations
import argparse,hashlib,json,struct,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from inspect_stratwad import blocks,sha,u32,aligned_inside,root_entries
MAGIC=b'PSPSWAD1'
HEADER=struct.Struct('<8sIIII32s')
ARCHIVE=struct.Struct('<32sIIIII')
RECORD=struct.Struct('<III32s')
def extract(path,decode):
    fi,rel,rel_sha=blocks(path,decode);roots=root_entries(rel,0x8000010e)
    if len(roots)!=1:raise ValueError('expected authenticated R4S root')
    root=roots[0][1];assert aligned_inside(root,len(fi)-71)
    h=struct.unpack_from('<18I',fi,root);pa,pb,de=h[5],h[6],h[13]
    assert h[16]==root and all(root+4*i in rel for i in (5,6,13))
    assert aligned_inside(pa,len(fi)) and aligned_inside(pb,len(fi)) and aligned_inside(de,len(fi)) and pa<pb<=de
    targets=set()
    for i,x in enumerate(rel):
        if aligned_inside(x,len(fi)-3) and pb<=x<de and (i==0 or rel[i-1]>>31==0):
            v=u32(fi,x)
            if pa<=v<pb and v%4==0:targets.add(v)
    ends=targets|{pb};records=[]
    for s in sorted(targets):
        if s+8>pb:continue
        f0,words=struct.unpack_from('<2I',fi,s)
        if not (1<=f0<=512 and 4<=words<=(pb-s)//4):continue
        e=s+words*4
        if e not in ends:continue
        records.append((s,words,f0,hashlib.sha256(fi[s:e]).digest()))
    # This layout was verified non-overlapping on all original archives.
    assert all(a[0]+4*a[1]<=b[0]for a,b in zip(records,records[1:]))
    return hashlib.sha256(fi).digest(),len(fi),pa,pb-pa,tuple(records)
def build(resources,decode):
    paths=sorted(resources.glob('*.r4s'));assert paths,'original R4S archives missing'
    dedup={};source_instances=0
    for p in paths:
        key,fi,start,n,rows=extract(p,decode);source_instances+=len(rows)
        v=(fi,start,n,rows)
        if key in dedup:assert dedup[key]==v,'same SHA with differing metadata'
        else:dedup[key]=v
    arch=bytearray();records=bytearray();at=0
    for key,(fi,start,n,rows) in sorted(dedup.items()):
        arch.extend(ARCHIVE.pack(key,fi,start,n,at,len(rows)))
        for row in rows:records.extend(RECORD.pack(*row))
        at+=len(rows)
    payload=arch+records
    blob=HEADER.pack(MAGIC,1,len(dedup),at,len(payload),hashlib.sha256(payload).digest())+payload
    info={'format':'PSPSWAD1','original_archives':len(paths),'unique_fileinfo_archives':len(dedup),
      'source_record_instances':source_instances,'indexed_record_instances':at,'bytes':len(blob),'sha256':sha(blob),
      'note':'Offline bounded original record metadata only; entry/native lowering and lifecycle guard separate.'}
    return blob,info
def validate(blob):
    if len(blob)<HEADER.size:raise ValueError('truncated header')
    magic,version,na,nr,pbytes,digest=HEADER.unpack_from(blob)
    if magic!=MAGIC or version!=1 or not 0<na<=4096 or nr>1000000:raise ValueError('identity or count')
    if pbytes!=na*ARCHIVE.size+nr*RECORD.size or len(blob)!=HEADER.size+pbytes or hashlib.sha256(blob[HEADER.size:]).digest()!=digest:raise ValueError('payload bounds or digest')
    last=None;nextrecord=0
    for i in range(na):
        key,fi,start,n,first,count=ARCHIVE.unpack_from(blob,HEADER.size+i*ARCHIVE.size)
        if last is not None and key<=last:raise ValueError('archive order')
        last=key
        if not fi or start%4 or n%4 or start+n>fi or first!=nextrecord or first+count>nr:raise ValueError('archive range')
        previous=start
        for j in range(first,first+count):
            off,words,f0,h=RECORD.unpack_from(blob,HEADER.size+na*ARCHIVE.size+j*RECORD.size)
            if not 1<=f0<=512 or words<4 or off%4 or off<previous or off+4*words>start+n:raise ValueError('record extent')
            previous=off+4*words
        nextrecord+=count
    if nextrecord!=nr:raise ValueError('unowned records')
    return {'archives':na,'records':nr}
def main():
 p=argparse.ArgumentParser();p.add_argument('resources',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
 blob,info=build(a.resources,decode_block);assert validate(blob)['records']==info['indexed_record_instances']
 # Atomic publication; short/corrupt sidecars cannot masquerade as success.
 tmp=a.out.with_suffix(a.out.suffix+'.tmp');tmp.write_bytes(blob);tmp.replace(a.out)
 print(json.dumps(info,indent=2))
if __name__=='__main__':main()
