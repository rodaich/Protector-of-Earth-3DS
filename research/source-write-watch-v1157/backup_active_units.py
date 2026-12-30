"""Owner-local recovery of actual compiled AOT test overlays around reconfigure.
Never publish these generated game bodies.
"""
from pathlib import Path
import argparse,re,shutil,hashlib,json
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def paths(arm):
 out=set()
 for line in (arm/'build.ninja').read_text().splitlines():
  if line.startswith('build ')and re.search(r'generated_(?:unit_\d+|registry)\.o:',line):
   s=Path(line.split(':',1)[1].split()[1]).resolve();out.add(s)
 for p in (arm/'gpu-v31').glob('*'):
  if p.is_file():out.add(p.resolve())
 return sorted(out)
def main():
 p=argparse.ArgumentParser();p.add_argument('mode',choices=['save','restore','verify']);p.add_argument('arm',type=Path);p.add_argument('backup',type=Path);a=p.parse_args();arm=a.arm.resolve()
 current=paths(arm);m=a.backup/'manifest.json'
 if a.mode=='save':
  a.backup.mkdir(parents=True,exist_ok=True);rows=[]
  for i,src in enumerate(current):
   q=a.backup/str(i);shutil.copy2(src,q);rows.append({'src':str(src),'copy':q.name,'sha256':sha(q)})
  m.write_text(json.dumps(rows,indent=2));print('Saved',len(rows),'active source overlays')
 else:
  rows=json.loads(m.read_text());expected={Path(r['src'])for r in rows}
  assert set(current)==expected, 'Configured source path set changed; inspect before restoring'
  for r in rows:
   src=Path(r['src']);q=a.backup/r['copy'];assert sha(q)==r['sha256']
   if a.mode=='restore' and sha(src)!=r['sha256']:shutil.copy2(q,src)
   assert sha(src)==r['sha256'],str(src)
  print(a.mode,'all',len(rows),'exact active sources')
if __name__=='__main__':main()
