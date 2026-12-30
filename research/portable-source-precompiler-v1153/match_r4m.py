"""Owner-local exact mapping of observed original raw GE geometry to source R4M bytes.
No approximated meshes, no external music/assets, no public game data output.
"""
from __future__ import annotations
import argparse,hashlib,json,struct,sys
from pathlib import Path
HEADER=struct.Struct('<8sI5Q'); RECORD=struct.Struct('<11I2Q'); LIMIT=2*1024*1024

def fnv(v,i):
 h=1469598103934665603
 for seq in (v,i):
  for x in seq:h=((h^x)*1099511628211)&0xffffffffffffffff
 return h

def parse(path):
 data=path.read_bytes();assert len(data)>=HEADER.size
 magic,n,seen,bad,overflow,exceptions,used=HEADER.unpack_from(data);assert magic==b'P3GEO131' and n<=768 and used<=LIMIT
 at=HEADER.size;rows=[];total=0
 for j in range(n):
  assert at+RECORD.size<=len(data);vt,stride,vertices,count,prim,lo,isize,weights,morphs,vn,ixn,occ,hash=RECORD.unpack_from(data,at);at+=RECORD.size
  assert vn and vn+ixn<=131072 and vertices*stride==vn and count*isize==ixn and morphs==1 and at+vn+ixn<=len(data) and occ
  v=data[at:at+vn];i=data[at+vn:at+vn+ixn];at+=vn+ixn;assert fnv(v,i)==hash
  rows.append({'id':j,'vt':vt,'stride':stride,'vertices':vertices,'count':count,'prim':prim,'lo':lo,'isize':isize,'weights':weights,'morphs':morphs,'observations':occ,'v':v,'i':i,'vertex_match':None,'index_match':None});total+=vn+ixn
 assert at==len(data) and total==used and sum(r['observations']for r in rows)+bad+overflow+exceptions==seen
 return rows,{'records':n,'all_draws':seen,'invalid':bad,'overflow':overflow,'allocation_exceptions':exceptions,'captured_bytes':used}

def sections(path,decode_block):
 with path.open('rb')as f:
  header=f.read(0x198);assert len(header)==0x198 and header[:4]==b'BIGB'
  u=lambda off:struct.unpack_from('<I',header,off)[0]
  data_off=u(4);assert data_off>=0x198;f.seek(data_off);d=f.read(16);assert len(d)==16
  _,_,memsz,memunit=struct.unpack('<4I',d);memstart=memunit<<11
  fs=u(0x8C)or u(0x84);rs=u(0x90)or u(0x88);assert fs<=256*1024*1024 and memsz<=256*1024*1024
  assert data_off+16+fs+rs<=memstart<=path.stat().st_size and memstart+memsz<=path.stat().st_size
  fi=f.read(fs);assert len(fi)==fs;decoded,_=decode_block(fi,u(0x8C),u(0x84),'file-info');yield 'file-info',decoded
  f.seek(memstart);mem=f.read(memsz);assert len(mem)==memsz;yield 'memory',mem

def match(rows,paths,decode_block):
 errors=[];visited=0
 for p in paths:
  if all(r['vertex_match'] and (not r['i'] or r['index_match'])for r in rows):break
  try:
   blocks=list(sections(p,decode_block))
   for section,data in blocks:
    section_sha=None
    def search(raw):
     nonlocal section_sha
     if len(raw)<16:return None
     ix=data.find(raw)
     if ix<0:return None
     assert data[ix:ix+len(raw)]==raw
     if section_sha is None:section_sha=hashlib.sha256(data).hexdigest()
     return {'file':p.name,'section':section,'section_sha256':section_sha,'offset':ix,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest(),'another_match_in_section':data.find(raw,ix+1)>=0}
    for r in rows:
     if r['vertex_match'] is None:r['vertex_match']=search(r['v'])
   # Only claim a source-associated index match if in the same archive as
   # the fully matched vertex bytes; short patterns are not sufficient.
   for r in rows:
    if not r['i'] or r['index_match'] or not r['vertex_match'] or r['vertex_match']['file']!=p.name or len(r['i'])<16:continue
    for section,data in blocks:
     ix=data.find(r['i'])
     if ix>=0:
      r['index_match']={'file':p.name,'section':section,'section_sha256':hashlib.sha256(data).hexdigest(),'offset':ix,'bytes':len(r['i']),'sha256':hashlib.sha256(r['i']).hexdigest(),'another_match_in_section':data.find(r['i'],ix+1)>=0};break
   visited+=1
  except (ValueError,AssertionError,OSError,struct.error)as e:errors.append({'file':p.name,'error':str(e)})
 return visited,errors

def main():
 ap=argparse.ArgumentParser();ap.add_argument('capture',type=Path);ap.add_argument('r4m_dir',type=Path);ap.add_argument('out',type=Path);ap.add_argument('--tools',type=Path,required=True);ap.add_argument('--prioritize',nargs='*',default=[]);a=ap.parse_args();sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
 rows,stats=parse(a.capture);files=list(a.r4m_dir.glob('*.r4m'));prior={n.casefold():i for i,n in enumerate(a.prioritize)};files.sort(key=lambda p:(prior.get(p.name.casefold(),len(prior)),p.name));visited,errors=match(rows,files,decode_block)
 v=[r for r in rows if r['vertex_match']];both=[r for r in v if not r['i'] or r['index_match']];report={'capture':stats,'archives_checked':visited,'errors':errors,'vertex_exact_records':len(v),'vertex_exact_occurrences':sum(r['observations'] for r in v),'complete_draw_exact_records':len(both),'complete_draw_exact_occurrences':sum(r['observations'] for r in both),'records':[{k:v for k,v in r.items()if k not in ('v','i')}for r in rows],'qualification':'Exact source-byte match only; original runtime conversion and visual parity still required. No source assets in this report.'};a.out.write_text(json.dumps(report,indent=2));print(json.dumps({k:v for k,v in report.items()if k not in ('records','errors')}))
if __name__=='__main__':main()
