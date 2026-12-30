"""Prepare all eligible owner-local source descriptors in bounded per-resource shards.
No candidate geometry distributed or accepted at runtime without live exact guard."""
import argparse,collections,json,sys,os
from pathlib import Path

def main():
 p=argparse.ArgumentParser();p.add_argument('manifest_dir',type=Path);p.add_argument('r4m_dir',type=Path);p.add_argument('out',type=Path);p.add_argument('--boot-sha',required=True);p.add_argument('--tools',type=Path,required=True);p.add_argument('--capture-tools',type=Path,required=True);p.add_argument('--bank-tools',type=Path,required=True);p.add_argument('--provenance',type=Path);a=p.parse_args();sys.path[:0]=[str(a.tools),str(a.capture_tools),str(a.bank_tools)];from inspect_r4_archive import decode_block;from match_r4m import sections;from build_mesh_bank import build
 a.out.mkdir(parents=True,exist_ok=True);groups=collections.defaultdict(dict);key=lambda r:(r['vertex_match']['offset'],r['vertices'],r['vt'],r['prim'])
 for f in sorted(a.manifest_dir.glob('*.mesh-candidates.json')):
  for r in json.loads(f.read_text())['records']:
   name=r['vertex_match']['file'];assert Path(name).name==name;groups[name][key(r)]=r
 # Preserve actual verified records, including other original descriptor shapes.
 if a.provenance:
  for r in json.loads(a.provenance.read_text())['records']:
   if r['vertex_match']and(not r['isize']or r['index_match']):
    name=r['vertex_match']['file'];assert Path(name).name==name;r['observed_in_original_replay']=True;r['actual_observations']=r['observations'];groups[name][key(r)]=r
 # Source-only candidate bank for actual raw geometries too large for the
 # existing normal resident cache. Keep the full original PC banks separate.
 groups={name:{k:r for k,r in rows.items() if not r['isize']and(r['vertices']>1024 or r['vertices']*r['stride']>32768)}for name,rows in groups.items()}
 groups={name:rows for name,rows in groups.items()if rows}
 rows=[];errors=[];summary=[]
 for name,records in sorted(groups.items()):
  remaining=list(records.values());part=0;total=0
  while remaining:
   target=a.out/f'{Path(name).stem}.resident.{part}.mesh.bin'
   try:r=build({'records':remaining},a.r4m_dir,lambda p:sections(p,decode_block),a.boot_sha,target,budget=1024*1024,include_keys=True)
   except(ValueError,AssertionError,OSError)as e:errors.append({'resource':name,'part':part,'remaining':len(remaining),'error':str(e)});break
   chosen=set(tuple(x)for x in r.pop('selected_keys'));assert chosen;old=len(remaining);remaining=[x for x in remaining if key(x)not in chosen];assert old-len(remaining)==len(chosen);total+=r['entries'];rows.append({'resource':name,'part':part,'shard':target.name,'entries':r['entries'],'bytes':r['bytes'],'sha256':r['sha256']});part+=1
  summary.append({'resource':name,'entries':total,'shards':part,'candidates':len(records),'remaining':len(remaining)})
 result={'version':2,'boot_sha':a.boot_sha,'shards':rows,'resource_summary':summary,'total_bytes':sum(r['bytes']for r in rows),'total_entries':sum(r['entries']for r in rows),'candidate_entries':sum(len(x)for x in groups.values()),'remaining':sum(x['remaining']for x in summary),'errors':errors,'qualification':'Large source-backed raw geometry candidates only; immutable resident selection guarded by exact live original draw.'}
 tmp=a.out/'index.json.tmp';tmp.write_text(json.dumps(result,indent=2));os.replace(tmp,a.out/'index.json');print(json.dumps({k:v for k,v in result.items()if k not in ('shards','resource_summary','errors')}));print('shards',len(rows),'resources',len(summary),'errors',len(errors),'largest',max((r['bytes']for r in rows),default=0))
if __name__=='__main__':main()
