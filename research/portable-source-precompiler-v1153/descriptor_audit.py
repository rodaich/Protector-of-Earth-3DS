"""Owner-local exact R4M mesh descriptor audit using source provenance and original relocation entries."""
import json,struct,sys,hashlib
from pathlib import Path

def read_fi_reloc(path,decode):
 with path.open('rb')as f:
  h=f.read(0x198);assert len(h)==0x198 and h[:4]==b'BIGB';u=lambda off:struct.unpack_from('<I',h,off)[0]
  off=u(4);assert off>=0x198;f.seek(off);head=f.read(16);assert len(head)==16
  fs=u(0x8c)or u(0x84);rs=u(0x90)or u(0x88);assert off+16+fs+rs<=path.stat().st_size
  fi,_=decode(f.read(fs),u(0x8c),u(0x84),'file-info');rel,_=decode(f.read(rs),u(0x90),u(0x88),'relocation');assert len(rel)%4==0
  return fi,struct.unpack('<'+'I'*(len(rel)//4),rel)

def audit(fi,words,rows):
 valid=[];exact=[];contained=[];refs=[];word=lambda off:struct.unpack_from('<I',fi,off)[0]
 for i,w in enumerate(words[:-1]):
  if w!=0x80000008:continue
  node=words[i+1]
  if node+0x30>len(fi):continue
  obj=word(node+0x2c)
  if obj+0x30>len(fi):continue
  mesh=word(obj+0x20)
  if mesh+0x44>len(fi):continue
  ptr,n=struct.unpack_from('<2I',fi,mesh+0x3c)
  if ptr+20*n>len(fi)or n<3:continue
  valid.append({'node':node,'object':obj,'mesh':mesh,'ptr':ptr,'n':n})
 for r in rows:
  q=r['vertex_match'];x=q['offset'];n=r['vertices'];hits=[a for a in valid if a['ptr']==x and a['n']==n];cont=[a for a in valid if a['ptr']<=x and x+n*r['stride']<=a['ptr']+a['n']*20 and (x-a['ptr'])%20==0]
  if hits:exact.append({'id':r['id'],'observations':r['observations'],'hits':hits})
  elif cont:contained.append({'id':r['id'],'observations':r['observations'],'hits':cont})
  # Pair pointer and vertex-count in actual FI, and relocation-confirmed
  # pointer field where applicable. Do not infer unknown topology from it.
  needle=struct.pack('<2I',x,n);pos=0;positions=[]
  while True:
   p=fi.find(needle,pos)
   if p<0:break
   if p%4==0:positions.append(p)
   pos=p+1
  refs.append({'id':r['id'],'ptr_count_pairs':positions,'relocation_confirmed':[]})
 normal=set(x for x in words if not x&0x80000000 and x+4<=len(fi)and x%4==0)
 for row in refs:row['relocation_confirmed']=[p for p in row['ptr_count_pairs']if p in normal]
 return {'candidate_first_mesh_count':len(valid),'unique_first_meshes':len({(a['mesh'],a['ptr'],a['n'])for a in valid}),'exact_descriptor_count':len(exact),'exact_descriptor_draws':sum(x['observations']for x in exact),'contained_descriptor_count':len(contained),'contained_descriptor_draws':sum(x['observations']for x in contained),'raw_pointer_count_pairs':sum(bool(x['ptr_count_pairs'])for x in refs),'relocation_confirmed_pairs':sum(bool(x['relocation_confirmed'])for x in refs),'exact':exact,'contained':contained,'pointer_count_refs':refs,'source_sha256':hashlib.sha256(fi).hexdigest()}
if __name__=='__main__':
 path,provenance,out,tools=map(Path,sys.argv[1:5]);sys.path.insert(0,str(tools));from inspect_r4_archive import decode_block
 fi,rel=read_fi_reloc(path,decode_block);rows=[r for r in json.loads(provenance.read_text())['records']if r['vertex_match']and r['vertex_match']['file']==path.name and r['vertex_match']['section']=='file-info'];assert all(r['stride']==20 and hashlib.sha256(fi).hexdigest()==r['vertex_match']['section_sha256']for r in rows)
 result=audit(fi,rel,rows);out.write_text(json.dumps(result,indent=2));print(json.dumps({k:v for k,v in result.items()if k not in ('exact','contained','pointer_count_refs')}))
