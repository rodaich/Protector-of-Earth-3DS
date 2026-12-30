"""Extend a verified local FI geometry atlas through exact texture ranges.
This file contains no original asset bytes. Output stays owner-local.
"""
import argparse,hashlib,json,struct,sys,os,tempfile
from pathlib import Path
HEADER=struct.Struct('<8s64s4I32s');REC=struct.Struct('<10IQ')
def build(atlas,certificate,source,out,decoder):
 d=atlas.read_bytes();magic,boot,start,size,n,total,sha=HEADER.unpack_from(d)
 assert magic==b'P3ATLS42' and total==len(d) and HEADER.size+REC.size*n+size==len(d)
 fi=dict(decoder(source))['file-info'];assert hashlib.sha256(fi).digest()==sha
 assert fi[start:start+size]==d[HEADER.size+REC.size*n:]
 rows=[x for x in json.loads(certificate.read_text())['textures'] if Path(x['source']['path']).name==source.name and x['source']['block']=='file_info']
 assert rows
 end=start+size
 for x in rows:
  ref=x['source'];off=ref['offset'];raw=fi[off:off+x['raw_bytes']];assert off>=start and len(raw)==x['raw_bytes'] and hashlib.sha256(raw).hexdigest()==ref['source_sha256']==x['raw_sha256']
  end=max(end,off+x['raw_bytes'])
 region=fi[start:end];total=HEADER.size+REC.size*n+len(region);assert total+n*40<=1024*1024
 out.parent.mkdir(parents=True,exist_ok=True)
 with tempfile.NamedTemporaryFile(dir=out.parent,delete=False)as f:
  tmp=Path(f.name);f.write(HEADER.pack(magic,boot,start,len(region),n,total,sha));f.write(d[HEADER.size:HEADER.size+REC.size*n]);f.write(region)
 os.replace(tmp,out)
 return {'geometry_records':n,'texture_records':len(rows),'original_geometry_span_bytes':size,'extended_source_span_bytes':len(region),'file_bytes':total,'sha256':hashlib.sha256(out.read_bytes()).hexdigest()}
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('atlas',type=Path);p.add_argument('certificate',type=Path);p.add_argument('source',type=Path);p.add_argument('output',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--capture-tools',type=Path,required=True);a=p.parse_args();sys.path[:0]=[str(a.tools),str(a.capture_tools)];from inspect_r4_archive import decode_block;from match_r4m import sections
 print(json.dumps(build(a.atlas,a.certificate,a.source,a.output,lambda p:sections(p,decode_block)),indent=2))
