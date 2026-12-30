"""Export owner-private hot source recipes without original instruction
words; reconstruct exactly from the user's original FileInfo and verified
record catalogue at builder time. Generic reusable code only. Recipe and
rebuilt generated plan are owner-local; no proprietary original code or
asset bytes are distributed.
"""
from pathlib import Path
import argparse,collections,hashlib,json,struct,sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'v1180'))
from inspect_stratwad import blocks,sha,u32,aligned_inside
BOOT='054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee'
SCHEMA='native-source-recipe-1219-v1'
def write(p,d):p.write_text(json.dumps(d,indent=2))
def export(plan,index,boot,out):
 assert sha(boot.read_bytes())==BOOT
 d=json.loads(plan.read_text());idx={x['archive']:x for x in json.loads(index.read_text())['private_index']}
 recipes={}
 for key,b in d['private_blocks'].items():
  steps=b['steps_private'];payload=b''.join(struct.pack('<III',v['offset'],int(v['word'],16),v['width'])for v in steps)
  assert sha(payload)==key and len(steps)==b['instructions']
  recipes[key]={k:v for k,v in b.items()if k!='steps_private'}
  recipes[key]['step_positions']=[{'offset':v['offset'],'width':v['width']}for v in steps]
 groups=collections.defaultdict(list)
 for b in d['private_bindings']:groups[b['archive']].append({k:v for k,v in b.items()if k!='archive'})
 archives=[{'archive':name,'file_info_sha256':idx[name]['file_info_sha256'],'relocation_sha256':idx[name]['relocation_sha256'],'bindings':rows}for name,rows in sorted(groups.items())]
 # No packed words or original operand bytes in recipe. Summary is aggregate.
 recipe={'schema':SCHEMA,'boot_sha256':BOOT,'summary':d['summary'],'blocks':recipes,'archives':archives}
 assert not any('word'in s for b in recipes.values()for s in b['step_positions'])
 write(out,recipe)
 return {'blocks':len(recipes),'archives':len(archives),'bindings':sum(len(v)for v in groups.values()),'recipe_bytes':out.stat().st_size,'original_packed_words_embedded':0}
def rebuild(recipe_path,records,resources,tools,boot,out):
 recipe=json.loads(recipe_path.read_text());assert recipe['schema']==SCHEMA and recipe['boot_sha256']==BOOT and sha(boot.read_bytes())==BOOT
 sys.path.insert(0,str(tools));from inspect_r4_archive import decode_block
 recidx={r['archive']:{x['start']:x for x in r['records']if not x['overlaps_other_candidate']}for r in json.loads(records.read_text())['private_records']}
 generated={};bindings=[];stats=collections.Counter()
 for ar in recipe['archives']:
  name=ar['archive'];assert Path(name).name==name
  fi,rel,rsha=blocks(resources/name,decode_block)
  if sha(fi)!=ar['file_info_sha256'] or rsha!=ar['relocation_sha256']:raise ValueError('original source archive identity differs')
  rr=recidx[name];records_verified=set()
  for row in ar['bindings']:
   key=row['native_block_key'];b=recipe['blocks'][key];positions=b['step_positions']
   r=rr[row['record_start']];lo,hi=r['start'],r['end_exclusive'];dig=row['record_sha256']
   assert r['raw_record_sha256']==dig
   if lo not in records_verified:assert sha(fi[lo:hi])==dig;records_verified.add(lo)
   base=lo+row['entry_offset_in_record'];assert lo<=base<base+b['source_span_bytes']<=hi
   assert positions[0]['offset']==0 and len(positions)==b['instructions'] and all(v['offset']%4==0 and 0<=v['offset']<b['source_span_bytes'] for v in positions)
   assert all(x['width']>0 and x['offset']+4*x['width']==y['offset']for x,y in zip(positions,positions[1:]))
   assert positions[-1]['offset']+4*max(1,positions[-1]['width'])==b['source_span_bytes']
   steps=[{'offset':v['offset'],'width':v['width'],'word':f'{u32(fi,base+v["offset"]):08x}'}for v in positions]
   if sha(b''.join(struct.pack('<III',v['offset'],int(v['word'],16),v['width'])for v in steps))!=key:raise ValueError('original source instruction identity differs')
   value={k:v for k,v in b.items()if k!='step_positions'};value['steps_private']=steps
   if key in generated:assert generated[key]==value
   else:generated[key]=value
   bindings.append({'archive':name,**row});stats['verified_bindings']+=1
  stats['verified_records']+=len(records_verified);stats['verified_archives']+=1
 assert set(generated)==set(recipe['blocks'])
 write(out,{'summary':recipe['summary'],'private_blocks':generated,'private_bindings':bindings})
 return {'reconstructed_original_blocks':len(generated),'reconstructed_original_steps':sum(x['instructions']for x in generated.values()),**dict(stats),'owner_local_only':True}
if __name__=='__main__':
 p=argparse.ArgumentParser();sub=p.add_subparsers(dest='mode',required=True)
 e=sub.add_parser('export');e.add_argument('plan',type=Path);e.add_argument('index',type=Path);e.add_argument('--boot',type=Path,required=True);e.add_argument('--out',type=Path,required=True)
 b=sub.add_parser('rebuild');b.add_argument('recipe',type=Path);b.add_argument('records',type=Path);b.add_argument('resources',type=Path);b.add_argument('--tools',type=Path,required=True);b.add_argument('--boot',type=Path,required=True);b.add_argument('--out',type=Path,required=True)
 a=p.parse_args();r=export(a.plan,a.index,a.boot,a.out)if a.mode=='export'else rebuild(a.recipe,a.records,a.resources,a.tools,a.boot,a.out);print(json.dumps(r,indent=2))
