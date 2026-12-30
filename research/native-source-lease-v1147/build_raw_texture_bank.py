"""Prepare immutable PSP texture bytes from the owner's original R4 source.
Input certificate contains descriptor and source offset metadata only.
No original texture bytes or recordings are part of this program.
"""
import argparse,struct,json,hashlib,sys,os,tempfile
from pathlib import Path
HEADER=struct.Struct('<8s64sII');RECORD=struct.Struct('<9QIIQ');MAGIC=b'P3TXRW46';LIMIT=2*1024*1024
def fnv(data):
 h=1469598103934665603
 for x in data:h=((h^x)*1099511628211)&0xffffffffffffffff
 return h
def build(certificate,src,out,boot,decoder,*,groups=(),budget=LIMIT):
 assert len(boot)==64 and HEADER.size<budget<=LIMIT
 cert=json.loads(certificate.read_text());rows=[];seen=set();cache={}
 for r in sorted(cert['textures'],key=lambda x:(x['source']['path'],x['source']['offset'],x['key'])):
  ref=r['source'];name=Path(ref['path']).name
  if groups and not any(name.startswith(g)for g in groups):continue
  assert name.endswith(('.r4m','.r4s')) and ref['layout']=='exact_raw'
  if name not in cache:cache.clear();cache[name]=dict(decoder(src/name))
  block=ref['block'].replace('_','-');d=cache[name][block];off=ref['offset'];n=r['raw_bytes'];raw=d[off:off+n]
  assert len(raw)==n and hashlib.sha256(raw).hexdigest()==r['raw_sha256']==ref['source_sha256']
  key=tuple(r['key']);assert len(key)==9
  if key in seen:continue
  seen.add(key);rows.append((key,raw))
 rows.sort(key=lambda x:x[0]);total=HEADER.size;selected=[]
 for k,raw in rows:
  if total+len(raw)+RECORD.size+(len(selected)+1)*128>budget:continue
  selected.append((k,raw));total+=len(raw)+RECORD.size
 assert selected;out.parent.mkdir(parents=True,exist_ok=True)
 with tempfile.NamedTemporaryFile(dir=out.parent,delete=False)as f:
  tmp=Path(f.name);f.write(HEADER.pack(MAGIC,boot.encode(),len(selected),total))
  for key,raw in selected:f.write(RECORD.pack(*key,len(raw),0,fnv(raw)));f.write(raw)
 os.replace(tmp,out)
 return {'entries':len(selected),'eligible':len(rows),'bytes':total,'source_bytes':sum(len(x[1])for x in selected),'sha256':hashlib.sha256(out.read_bytes()).hexdigest()}
def main():
 p=argparse.ArgumentParser();p.add_argument('certificate',type=Path);p.add_argument('source',type=Path);p.add_argument('output',type=Path);p.add_argument('--boot-sha',required=True);p.add_argument('--tools',type=Path,required=True);p.add_argument('--capture-tools',type=Path,required=True);p.add_argument('--group',action='append',default=[]);p.add_argument('--budget',type=int,default=LIMIT);a=p.parse_args();sys.path[:0]=[str(a.tools),str(a.capture_tools)];from inspect_r4_archive import decode_block;from match_r4m import sections
 print(json.dumps(build(a.certificate,a.source,a.output,a.boot_sha,lambda p:sections(p,decode_block),groups=a.group,budget=a.budget),indent=2))
if __name__=='__main__':main()
