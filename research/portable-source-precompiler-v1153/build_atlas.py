"""Owner-local source FI geometry-region atlas. Only original local source bytes."""
from pathlib import Path
import argparse,hashlib,struct,json,sys,os,tempfile
HEADER=struct.Struct('<8s64s4I32s');REC=struct.Struct('<10IQ');MAGIC=b'P3ATLS42';LIMIT=1024*1024

def fnv(data):
 h=1469598103934665603
 for x in data:h=((h^x)*1099511628211)&0xffffffffffffffff
 return h

def build(rows,fi,boot,out):
 rows=[r for r in rows if r['vertex_match']and r['vertex_match']['section']=='file-info'];assert rows and len(boot)==64
 name=rows[0]['vertex_match']['file'];sha=hashlib.sha256(fi).hexdigest();assert all(r['vertex_match']['file']==name and r['vertex_match']['section_sha256']==sha for r in rows)
 start=min(r['vertex_match']['offset']for r in rows);end=max(r['vertex_match']['offset']+r['vertex_match']['bytes']for r in rows);assert 0<=start<end<=len(fi) and end-start<=LIMIT
 pairs=[]
 for r in rows:
  ref=r['vertex_match'];off=ref['offset'];n=ref['bytes'];raw=fi[off:off+n];assert len(raw)==r['stride']*r['vertices']and hashlib.sha256(raw).hexdigest()==ref['sha256'];pairs.append(REC.pack(*[r[k]for k in('vt','stride','vertices','count','prim','lo','isize','weights')],n,off,fnv(raw)))
 span=fi[start:end];total=HEADER.size+len(pairs)*REC.size+len(span);assert total<=LIMIT;out.parent.mkdir(parents=True,exist_ok=True)
 with tempfile.NamedTemporaryFile(dir=out.parent,delete=False)as f:tmp=Path(f.name);f.write(HEADER.pack(MAGIC,boot.encode(),start,len(span),len(pairs),total,hashlib.sha256(fi).digest()));f.writelines(pairs);f.write(span)
 os.replace(tmp,out);return {'source_region_bytes':len(span),'source_records':len(pairs),'atlas_bytes':total,'sha256':hashlib.sha256(out.read_bytes()).hexdigest()}

def main():
 p=argparse.ArgumentParser();p.add_argument('manifest',type=Path);p.add_argument('r4m',type=Path);p.add_argument('out',type=Path);p.add_argument('--boot-sha',required=True);p.add_argument('--tools',type=Path,required=True);p.add_argument('--capture-tools',type=Path,required=True);a=p.parse_args();sys.path[:0]=[str(a.tools),str(a.capture_tools)];from inspect_r4_archive import decode_block;from match_r4m import sections
 rows=json.loads(a.manifest.read_text())['records'];fi=next(data for name,data in sections(a.r4m,decode_block)if name=='file-info');print(json.dumps(build(rows,fi,a.boot_sha,a.out),indent=2))
if __name__=='__main__':main()
