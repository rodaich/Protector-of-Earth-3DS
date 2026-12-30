"""Builder-side conservative original R4M static strip schema discovery.
The first scene's verified padded descriptor signatures is verified by V1131 actual draws;
unknown resources remain candidate-only until the live GE layout/prim/raw bytes match.
"""
import argparse,hashlib,json,struct,sys,collections,math
from pathlib import Path
from descriptor_audit import read_fi_reloc
VT=0x19e;STRIDE=20;PRIM=4

def candidates(fi,rel,name,observed):
 word=lambda x:struct.unpack_from('<I',fi,x)[0]
 # Refuse special-command immediate arguments; accept only ordinary aligned
 # relocation positions and the exact checked descriptor words before pointer.
 normal=set(x for i,x in enumerate(rel)if not x&0x80000000 and(i==0 or not rel[i-1]&0x80000000)and x%4==0 and x>=20 and x+8<=len(fi))
 sha=hashlib.sha256(fi).hexdigest();rows={}
 for p in sorted(normal):
  pads=[z for z in range(4) if p>=(3+z)*4 and tuple(word(p-o)for o in range((3+z)*4,0,-4))==(1,0xffffffff,VT)+(0,)*z]
  compact=(p%16==0 and p+12<=len(fi) and word(p)==p+64 and word(p+8)==0)
  if len(pads)!=1 and not compact:continue
  offset,n=struct.unpack_from('<2I',fi,p)
  if not 3<=n<=65535 or offset%4 or offset+STRIDE*n>len(fi):continue
  # Typed original vertex record consists of UV16, RGBA8 and float32 XYZ.
  if any(not all(math.isfinite(v)for v in struct.unpack_from('<3f',fi,offset+i*STRIDE+8))for i in range(n)):continue
  raw=fi[offset:offset+STRIDE*n];key=(offset,n);obs=observed.get(key,0)
  if key not in rows:rows[key]={'vt':VT,'stride':STRIDE,'vertices':n,'count':n,'prim':PRIM,'lo':0,'isize':0,'weights':0,'morphs':1,'observations':max(1,obs),'observed_in_original_replay':bool(obs),'actual_observations':obs,'descriptor_pointer_count_offsets':[],'descriptor_padding_words':pads[0]if len(pads)==1 else None,'compact_pointer_plus64':compact,'vertex_match':{'file':name,'section':'file-info','section_sha256':sha,'offset':offset,'bytes':len(raw),'sha256':hashlib.sha256(raw).hexdigest()},'index_match':None}
  rows[key]['descriptor_pointer_count_offsets'].append(p)
 return list(rows.values())

def main():
 p=argparse.ArgumentParser();p.add_argument('r4m_dir',type=Path);p.add_argument('out',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--provenance',type=Path);p.add_argument('--one');a=p.parse_args();sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
 obs=collections.defaultdict(dict)
 if a.provenance:
  for r in json.loads(a.provenance.read_text())['records']:
   q=r['vertex_match']
   if q and q['section']=='file-info'and r['vt']==VT and r['stride']==STRIDE and r['prim']==PRIM:obs[q['file']][(q['offset'],r['vertices'])]=r['observations']
 a.out.mkdir(parents=True,exist_ok=True);summary=[];errors=[]
 for file in sorted(a.r4m_dir.glob('*.r4m')):
  if a.one and file.name!=a.one:continue
  try:fi,rel=read_fi_reloc(file,decode_block);rows=candidates(fi,rel,file.name,obs[file.name])
  except (ValueError,AssertionError,OSError,struct.error)as e:errors.append({'file':file.name,'error':str(e)});continue
  if not rows:continue
  (a.out/(file.stem+'.mesh-candidates.json')).write_text(json.dumps({'schema':'verified-padded-or-compact-R4M-static-strip-candidate-v1139','records':rows},indent=2));summary.append({'file':file.name,'candidates':len(rows),'bytes':sum(r['vertex_match']['bytes']for r in rows),'actual_verified':sum(bool(r['observed_in_original_replay'])for r in rows),'actual_draws':sum(r['actual_observations']for r in rows)})
 result={'files':len(summary),'candidates':sum(x['candidates']for x in summary),'unique_source_bytes':sum(x['bytes']for x in summary),'actual_verified':sum(x['actual_verified']for x in summary),'actual_draws':sum(x['actual_draws']for x in summary),'errors':errors,'files_detail':summary,'qualification':'Candidate-only outside observed records; live original VTYPE, topology, full raw byte equality required.'};(a.out/'summary.json').write_text(json.dumps(result,indent=2));print(json.dumps({k:v for k,v in result.items()if k not in ('errors','files_detail')}))
if __name__=='__main__':main()
