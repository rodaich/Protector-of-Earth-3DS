#!/usr/bin/env python3
"""Inventory user-provided original RIFF/ATRAC assets locally, no audio output.
An offline builder can use this generic scanner on extracted resources."""
from pathlib import Path
import argparse,hashlib,json,mmap,struct
p=argparse.ArgumentParser();p.add_argument('resources',type=Path);p.add_argument('--sizes',default='');p.add_argument('--output',type=Path,required=True);a=p.parse_args()
wanted={int(x)for x in a.sizes.split(',')if x};rows=[];seen=set()
def u32(m,i):return struct.unpack_from('<I',m,i)[0]
for path in sorted(a.resources.rglob('*')):
 if not path.is_file()or path.suffix.lower()not in ('.r4s','.r4m','.at3','.bin'):continue
 if path.stat().st_size<44:continue
 with path.open('rb')as f,mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ)as m:
  pos=0
  while True:
   i=m.find(b'RIFF',pos)
   if i<0:break
   pos=i+4
   if i+12>len(m)or m[i+8:i+12]!=b'WAVE':continue
   total=u32(m,i+4)+8
   if total<44 or i+total>len(m):continue
   at=i+12;fmt=None;data=None;loop=False
   while at+8<=i+total:
    tag=m[at:at+4];n=u32(m,at+4)
    if at+8+n>i+total:break
    if tag==b'fmt ' and n>=16:fmt=m[at+8:at+8+n]
    if tag==b'smpl' and n>=60 and u32(m,at+8+28)>0:loop=True
    if tag==b'data':data=(at+8-i,n);break
    at+=8+n+(n&1)
   if not fmt or not data or len(fmt)<40:continue
   fmt_tag,ch,rate,byte_rate,block,bits=struct.unpack_from('<HHIIHH',fmt)
   if fmt_tag!=0xfffe or u32(fmt,24)!=0xe923aabf or ch!=2 or block!=376 or rate<8000 or rate>48000:continue
   off,n=data
   if n<block or n%block or (wanted and n not in wanted):continue
   view=memoryview(m)[i:i+off+n]
   digest=hashlib.sha256(view).hexdigest();view.release()
   if digest in seen:continue
   seen.add(digest)
   prefix=m[i:i+off+block]
   key=14695981039346656037
   for x in prefix:key=((key^x)*1099511628211)&((1<<64)-1)
   rows.append(dict(path=str(path.relative_to(a.resources)),riff=i,riff_bytes=total,data_offset=off,data_bytes=n,channels=ch,rate=rate,block=block,samples=2048,loop_metadata=loop,frame_count=n//block,identity_sha256=digest,prefix_fnv64=f'{key:016x}'))
a.output.write_text(json.dumps({'selected':len(rows),'encoded_bytes':sum(r['data_bytes']for r in rows),'estimated_cache_bytes':sum(64+r['data_offset']+r['block']+r['frame_count']*(r['block']+12+8192)for r in rows),'tracks':rows},indent=2))
print('eligible unique tracks',len(rows),'encoded bytes',sum(r['data_bytes']for r in rows))
