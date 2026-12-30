"""Build bounded scene-group preload banks from owner-local verified source banks.
No original asset bytes are embedded in this source. Banks are created locally.
"""
from pathlib import Path
import argparse,struct,hashlib,json,collections,os,tempfile
HEADER=struct.Struct('<8s64sII');REC=struct.Struct('<12I2Q');LIMIT=1024*1024
def fnv(*parts):
 h=1469598103934665603
 for data in parts:
  for x in data:h=((h^x)*1099511628211)&0xffffffffffffffff
 return h
def parse(path,sha,boot):
 d=path.read_bytes();assert hashlib.sha256(d).hexdigest()==sha
 magic,identity,n,size=HEADER.unpack_from(d);assert magic==b'P3MESH32' and identity==boot.encode()and size==len(d)and 0<n<=768
 at=HEADER.size
 for _ in range(n):
  fields=REC.unpack_from(d,at);vt,stride,vertices,count,prim,lo,isize,weights,raw_n,idx_n,tri_n,attrs_n,digest,uses=fields
  assert raw_n==stride*vertices and idx_n==isize*count and 0<attrs_n<=6 and tri_n%3==0
  end=at+REC.size+20*attrs_n+raw_n+idx_n+2*tri_n
  assert end<=len(d)
  raw=d[at+REC.size+attrs_n*20:at+REC.size+attrs_n*20+raw_n+idx_n]
  assert fnv(raw)==digest
  yield (fields[:8],hashlib.sha256(raw).digest()),d[at:end],raw_n,uses
  at=end
 assert at==len(d)
def build(src,out):
 data=json.loads((src/'index.json').read_text());boot=data['boot_sha'];groups=collections.defaultdict(dict)
 for shard in data['shards']:
  name=shard['resource'];assert name[:2].isdigit()and name[2]=='_' and Path(shard['shard']).name==shard['shard']
  primary=name[3:5]=='01'
  for k,payload,raw,uses in parse(src/shard['shard'],shard['sha256'],boot):
   old=groups[name[:2]].get(k)
   row=(primary,payload,raw,uses,name)
   if old is None or (primary,uses)>(old[0],old[3]):groups[name[:2]][k]=row
 out.mkdir(parents=True,exist_ok=True);summary=[]
 for group,uniq in sorted(groups.items()):
  entries=sorted(uniq.values(),key=lambda row:(not row[0],-row[2]*max(row[3],1),row[4]))
  chosen=[];size=HEADER.size
  for item in entries:
   if len(chosen)>=768 or size+len(item[1])+(len(chosen)+1)*128>LIMIT:continue
   chosen.append(item);size+=len(item[1])
  assert chosen
  target=out/f'{group}_01.resident.0.mesh.bin'
  with tempfile.NamedTemporaryFile(dir=out,delete=False)as tmp:
   tmp.write(HEADER.pack(b'P3MESH32',boot.encode(),len(chosen),size));# Metadata priority, not a measured draw count. Favor the original
   # primary chunk over supplemental chunks when the GPU prefix is full.
   for item in chosen:
    primary,payload,raw,uses,name=item
    score=min(1_000_000,max(uses,1))*(1024 if primary else 1)
    tmp.write(payload[:REC.size-8]+struct.pack('<Q',score)+payload[REC.size:])
  os.replace(tmp.name,target)
  h=hashlib.sha256(target.read_bytes()).hexdigest();assert len(list(parse(target,h,boot)))==len(chosen)
  summary.append({'group':group,'candidate_entries':len(uniq),'selected_entries':len(chosen),'primary_candidates':sum(x[0]for x in entries),'primary_selected':sum(x[0]for x in chosen),'primary_priority_multiplier':1024,'bytes':size,'sha256':h})
 result={'boot_sha':boot,'priority_field':'synthetic preload ranking only, not measured observations','groups':summary,'total_bytes':sum(x['bytes']for x in summary),'candidate_entries_unique':sum(x['candidate_entries']for x in summary),'selected_entries':sum(x['selected_entries']for x in summary),'primary_candidates':sum(x['primary_candidates']for x in summary),'primary_selected':sum(x['primary_selected']for x in summary)}
 (out/'group-index.json').write_text(json.dumps(result,indent=2))
 return result
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('out',type=Path);a=p.parse_args();r=build(a.source,a.out);print(json.dumps({k:v for k,v in r.items()if k!='groups'}));print('groups=',len(r['groups']))
