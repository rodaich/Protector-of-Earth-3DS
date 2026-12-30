"""Owner-local closed-CFG source block plus guarded terminal-dispatch plan with actual successor
observations. Preserve operand reads in original handler; only instruction
word positions become constants. Relocated operands are never specialized.
No source words or guest addresses in public summary.
"""
from pathlib import Path
import argparse,bisect,collections,hashlib,importlib.util,json,struct,sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'v1180'))
spec=importlib.util.spec_from_file_location('delta',root/'v1189/analyze.py')
delta=importlib.util.module_from_spec(spec);spec.loader.exec_module(delta)
def main():
 p=argparse.ArgumentParser();p.add_argument('trace',type=Path);p.add_argument('regions',type=Path);p.add_argument('records',type=Path);p.add_argument('cfg',type=Path);p.add_argument('--out',type=Path,required=True);p.add_argument('--max-steps',type=int,default=12);p.add_argument('--limit',type=int,default=256);p.add_argument('--instruction-budget',type=int,default=1024);a=p.parse_args()
 assert 2<=a.max_steps<=24 and a.limit>0 and a.instruction_budget>0
 q,rows,_,_=delta.parse(a.trace);inventory=json.loads(a.cfg.read_text());primary=inventory['private_primary'];secondary=inventory['private_secondary']
 def eligible(pc):
  w,n,changed,d4,d8,d12,other,first,diff=rows[pc]
  if changed:return None
  op=w>>24;desc,reason=secondary.get(str((w>>12)&15),(None,None))if op==66 else primary[str(op)]
  if not desc:return None
  width=desc['words'];d=(d4,d8,d12)[width-1]
  if not d or d!=d4+d8+d12+other or diff or first!=pc+4*width:return None
  return w,width,d
 stable={pc:e for pc in rows if(e:=eligible(pc))}
 recs={x['archive']:sorted((z['start'],z['end_exclusive'],z['raw_record_sha256'])for z in x['records']if not z['overlaps_other_candidate'])for x in json.loads(a.records.read_text())['private_records']}
 starts={n:[z[0]for z in v]for n,v in recs.items()}
 groups=collections.defaultdict(set)
 for r in json.loads(a.regions.read_text())['private_regions']:
  n,s,e,off=r['archive'],r['guest_start'],r['guest_end_exclusive'],r['file_info_offset']
  rs=recs.get(n,());ss=starts.get(n,())
  if not rs:continue
  i=bisect.bisect_right(ss,off)-1
  for pc in range(s,e,4):
   src=off+pc-s
   while i+1<len(rs)and rs[i+1][0]<=src:i+=1
   if pc not in rows or rows[pc][2] or i<0:continue
   lo,hi,h=rs[i];width=stable[pc][1] if pc in stable else 1
   if lo<=src and src+4*width<=hi:groups[(n,s-off,lo,hi,h)].add(pc)
 # Derive explicit step offsets from actual observed +4/+8/+12 edges; no
 # speculative operand load, no assumption that unvisited bytes are code.
 candidates={};recipe=collections.defaultdict(dict);weights=collections.defaultdict(dict)
 for (n,base,lo,hi,h),pcs in groups.items():
  for start in sorted(pcs):
   if start not in stable:continue
   steps=[];pc=start
   while pc in pcs and pc in stable and len(steps)<a.max_steps:
    w,width,d=stable[pc];steps.append((pc-start,w,width,d));pc+=4*width
   # A dynamic/external/branch terminal is only decoded and handed to
   # the original live handler; no width or control-flow assumption.
   if steps and pc in pcs and pc not in stable and len(steps)<a.max_steps:
    steps.append((pc-start,rows[pc][0],0,rows[pc][1]))
   if len(steps)<2:continue
   key=hashlib.sha256(b''.join(struct.pack('<III',off,w,width)for off,w,width,_ in steps)).hexdigest()
   count=min(row[3]for row in steps[:-1]);count=min(count,rows[start+steps[-1][0]][1])
   if not count:continue
   src=start-base
   assert lo<=src and src+steps[-1][0]+4*max(1,steps[-1][2])<=hi
   candidates.setdefault(key,{'steps_private':[{'offset':off,'word':f'{w:08x}','width':width}for off,w,width,_ in steps],'instructions':len(steps),'source_span_bytes':steps[-1][0]+4*max(1,steps[-1][2])})
   recipe[key][(n,lo,src-lo,h)]={'archive':n,'record_sha256':h,'record_start':lo,'entry_offset_in_record':src-lo,'native_block_key':key,'instructions':len(steps),'source_span_bytes':candidates[key]['source_span_bytes']}
   weights[key][start]=max(count,weights[key].get(start,0))
 def value(k):return (candidates[k]['instructions']-1)*sum(weights[k].values())
 chosen=[];budget=0
 for k in sorted(candidates,key=lambda k:(-value(k),k)):
  if len(chosen)>=a.limit:break
  n=candidates[k]['instructions']
  if budget+n>a.instruction_budget:continue
  chosen.append(k);budget+=n
 # Actual runtime coverage unknown: report distinct observed PCs and
 # upper-bound dispatch exposure, not a prediction of physical FPS.
 covered=set();wide=set();terminal=set();starts_used=set()
 for k in chosen:
  for pc in weights[k]:
   starts_used.add(pc)
   for st in candidates[k]['steps_private']:
    covered.add(pc+st['offset'])
    if st['width']>1:wide.add(pc+st['offset'])
    if st['width']==0:terminal.add(pc+st['offset'])
  candidates[k]['observed_full_block_upper']=sum(weights[k].values());candidates[k]['observed_saved_dispatch_upper']=value(k)
 summary={'diagnostic_only':True,'total_original_vm_words':q[0],'actual_successor_proven_eligible_pcs':len(stable),'observed_eligible_visits':sum(rows[pc][1]for pc in stable),'candidate_distinct_sequences':len(candidates),'selected_blocks':len(chosen),'selected_instruction_budget':budget,
 'selected_source_bindings':sum(len(recipe[k])for k in chosen),'distinct_observed_selected_starts':len(starts_used),'selected_unique_pcs':len(covered),'selected_observed_visits':sum(rows[pc][1]for pc in covered),'selected_distinct_multiword_pcs':len(wide),'selected_multiword_visits':sum(rows[pc][1]for pc in wide),'selected_terminal_pcs':len(terminal),'selected_terminal_visits':sum(rows[pc][1]for pc in terminal),'overlapping_dispatch_upper':sum(value(k)for k in chosen),'note':'planning only; terminal width zero means original handler owns all continuation, no executed blocks or FPS gain'}
 assert chosen
 a.out.write_text(json.dumps({'summary':summary,'private_blocks':{k:candidates[k]for k in chosen},'private_bindings':[r for k in chosen for r in recipe[k].values()]},indent=2));print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
