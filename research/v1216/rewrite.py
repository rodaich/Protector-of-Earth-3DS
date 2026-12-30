"""Owner-local structural native source compiler: share exact suffixes
across source-proven blocks instead of cloning every instruction occurrence.
Each node preserves the original live word, table/target, transfer budget,
current-PC-relative successor and handler effects. The next node is
reachable only after the original next fetch; unknowns resume original
decode. No original words or generated game code are distributed.
"""
from pathlib import Path
import argparse,hashlib,importlib.util,json,re,struct
root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('v1202',root/'v1202/rewrite.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
p=m.p
def rewrite(unit,boot,plan,map_proof,header):
 s=unit.read_text();assert hashlib.sha256(s.encode()).hexdigest()==p.PIN
 ids={pc:int(i)for i,pc in re.findall(r'case (\d+)u: goto L_([0-9A-F]{8});',s)}
 table=p.original_table(boot);subtable=m.cfg.inv.subtype_table(boot);pri,sec,g,b=m.cfg.inventory(unit,boot)
 arrays,_=m.base.hm.parse(header.read_text());used={i for arr in arrays for _,i in arr}
 native=json.loads(plan.read_text())['private_blocks'];mapped=json.loads(map_proof.read_text())['private_native_ids']
 selected={};handlers=set()
 for key,i in mapped.items():
  if i not in used:continue
  steps=native[key]['steps_private'];raw=b''.join(struct.pack('<III',st['offset'],int(st['word'],16),st['width'])for st in steps)
  assert hashlib.sha256(raw).hexdigest()==key and len(steps)>=2 and steps[0]['offset']==0
  assert all(a['offset']+4*a['width']==b['offset']for a,b in zip(steps,steps[1:]))
  seq=tuple((int(st['word'],16),st['width'])for st in steps)
  assert all(m.descriptor(w,pri,sec)['words']==width for w,width in seq)
  selected[i]=seq
  handlers.update(node for w,_ in seq for node in m.descriptor(w,pri,sec)['nodes'])
 assert set(selected)==used
 suffixes={seq[i:]for seq in selected.values()for i in range(len(seq))}
 ordered=sorted(suffixes,key=lambda x:(len(x),x))
 nodeid={node:i+1 for i,node in enumerate(ordered)}
 def rename(s):return s.replace('v1197','v1216').replace('v1202','v1216').replace('V1202','V1216').replace('base1202','base1216')
 for t in handlers:s=p.one(s,'L_'+t+':'+b[t],'L_'+t+':'+rename(m.wrap(b[t])))
 s=p.one(s,'L_08847920:\n','L_08847920:\n    psp::v1216::post(ctx,v190_cache.value0,v190_cache.value1);\n')
 c=['L_088478C0:','    if(psp::v1216::enabled()){','      const auto binding1216=psp::v1216::lookup(v190_cache.value1);','      if(binding1216.valid)switch(binding1216.id){']
 for block,seq in sorted(selected.items()):
  c.append(f'      case {block}u: psp::v1216::mark(&psp::v1216::Stats::entries); goto V1216_NODE_{nodeid[seq]};')
 c+=['      default:break;','      }','    }','    goto V1216_ORIGINAL_DECODE;']
 for node in ordered:
  i=nodeid[node];(w,width)=node[0];last=len(node)==1
  c.extend([f'V1216_NODE_{i}:','    {','      const auto base1216=v190_cache.value1;'])
  st={'word':f'{w:08x}','width':width,'offset':0}
  c.append(rename(m.step_code(st,table,subtable,ids,pri,sec,g,b,0,i,last,0 if last else 4*width)))
  if not last:c.append(f'      goto V1216_NODE_{nodeid[node[1:]]};')
  c.append('    }')
 c+=['V1216_ORIGINAL_DECODE:','    psp::v1216::decode(ctx,v190_cache.value0,v190_cache.value1);','    {','      const auto word157=v190_cache.value0;']
 s=p.one(s,p.DECODE,'\n'.join(c));s=p.one(s,p.INC,p.INC+'\n#include "psp_source_block_runtime_v1216.hpp"')
 previous=sum(map(len,selected.values()))
 return s,dict(native_blocks=len(selected),original_per_block_instruction_occurrences=previous,shared_native_suffix_nodes=len(ordered),reduction_pct=100*(1-len(ordered)/previous),original_closed_cfg_nodes=len(handlers),source_offsets=sum(map(len,arrays)),generated_bytes=len(s))
if __name__=='__main__':
 parser=argparse.ArgumentParser();parser.add_argument('unit',type=Path);parser.add_argument('--boot',type=Path,required=True);parser.add_argument('--plan',type=Path,required=True);parser.add_argument('--map-proof',type=Path,required=True);parser.add_argument('--map-header',type=Path,required=True);parser.add_argument('--out',type=Path,required=True);a=parser.parse_args()
 s,r=rewrite(a.unit,a.boot,a.plan,a.map_proof,a.map_header);a.out.write_text(s);print(json.dumps(r,indent=2))
