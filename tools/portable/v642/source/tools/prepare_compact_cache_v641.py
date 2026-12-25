"""Portable local compressed cache preparation from an exact APC manifest.
Uses bundled self-contained apz_pack executable, never uploads cache bytes."""
import argparse,hashlib,json,os,subprocess
from pathlib import Path
def sha(p):
 h=hashlib.sha256()
 with p.open('rb')as f:
  for b in iter(lambda:f.read(1024*1024),b''):h.update(b)
 return h.hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('packer',type=Path);p.add_argument('output',type=Path);p.add_argument('--proof',type=Path,required=True);a=p.parse_args()
 manifest=json.loads((a.source/'manifest.json').read_text());assert manifest.get('local_only')
 a.output.mkdir(parents=True,exist_ok=True)
 previous={}
 if a.proof.exists():
  try:previous={r['key']:r for r in json.loads(a.proof.read_text())['rows']}
  except (ValueError,KeyError,TypeError):pass
 rows=[]
 for t in manifest['tracks']:
  k=t['key'];assert len(k)==16 and all(c in '0123456789abcdef' for c in k)
  src=a.source/(k+'.apc');dst=a.output/(k+'.apz')
  digest=sha(src);assert digest==t['sha256'] and src.stat().st_size==t['bytes']
  old=previous.get(k,{})
  if old.get('raw_sha256')==digest and dst.is_file() and sha(dst)==old.get('compressed_sha256'):
   rows.append({**old,'reused':True});continue
  work=dst.with_suffix('.new')
  if work.exists():work.unlink()
  r=subprocess.run([str(a.packer.resolve()),str(src.resolve()),str(work.resolve())],check=True,capture_output=True,text=True)
  assert 'APZ_EXACT_PASS' in r.stdout and work.is_file()
  os.replace(work,dst)
  rows.append({'key':k,'raw_sha256':digest,'compressed_sha256':sha(dst),'original_bytes':src.stat().st_size,'compressed_bytes':dst.stat().st_size,'reused':False})
 proof={'schema':'ben10-portable-local-apz-v641','local_only':True,'tracks':len(rows),'rows':rows,'original_bytes':sum(x['original_bytes']for x in rows),'compressed_bytes':sum(x['compressed_bytes']for x in rows)}
 a.proof.write_text(json.dumps(proof,indent=2)+'\n')
 print(json.dumps({k:v for k,v in proof.items()if k!='rows'}))
if __name__=='__main__':main()
