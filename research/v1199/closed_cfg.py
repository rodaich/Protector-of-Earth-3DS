"""Conservative original fixed-width VM handler CFG compiler eligibility.
Build a closed, acyclic, scalar/memory-only subgraph from the authenticated
owner-local generated original AOT. A fixed-width diagnosis without an
explicit cloneable control graph is insufficient. No original bodies
are included in this generic analysis module.
"""
from pathlib import Path
import argparse,hashlib,importlib.util,json,re,sys,collections
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'v1180'))
from plan_clusters import blocks,original_table
from match_live_pc import parse_trace
spec=importlib.util.spec_from_file_location('inventory',root/'v1184/handler_inventory.py')
inv=importlib.util.module_from_spec(spec);spec.loader.exec_module(inv)
ALLOWED={'if','static_cast','aot_mem.aot_load8','aot_mem.aot_load16','aot_mem.aot_load32','aot_mem.aot_store8','aot_mem.aot_store16','aot_mem.aot_store32'}
CALL=re.compile(r'\b([A-Za-z_][A-Za-z0-9_.]*(?:::[A-Za-z0-9_]+)*)\s*\(')
FORBIDDEN=re.compile(r'\b(?:entry_id|local_pc|jump_target|local_transfers)\b|ctx\.(?:pc|fpr|vfpu)|\bthrow\b|\bnew\b')
EDGE=inv.EDGE
def cfg(start,graph,bodies,max_nodes=24):
 exits=set();order=[];seen=set();paths=set()
 def walk(pc,delta,path):
  if pc in inv.NEXT:exits.add((pc,delta));return
  if pc in path:raise ValueError('cycle')
  if pc not in graph:raise ValueError('absent target')
  step,nexts,reason=graph[pc];body=bodies[pc]
  if reason:raise ValueError(reason)
  if FORBIDDEN.search(body):raise ValueError('non-scalar or dispatch state')
  if any(c not in ALLOWED for c in CALL.findall(body)):raise ValueError('nonlocal helper')
  if body.count('{')!=body.count('}'):raise ValueError('unbalanced local scopes')
  if pc not in seen:
   if len(seen)>=max_nodes:raise ValueError('node budget')
   seen.add(pc);order.append(pc)
  key=(pc,delta)
  if key in paths:return
  paths.add(key)
  for n in nexts:walk(n,delta+step,path|{pc})
 try:walk(start,0,set())
 except ValueError as e:return None,str(e)
 if len(exits)!=1:return None,'nonuniform exit width or destination'
 dest,delta=next(iter(exits))
 # V1197 audit's post/fetch point is original NEXT. Direct decode exit
 # without original NEXT cannot reuse that protocol yet.
 if dest!='08847920' or delta not in (0,4,8):return None,'unsupported exit/fetch/width'
 return {'words':1+delta//4,'nodes':order,'entry':start,'exit':dest},None
def inventory(unit,boot):
 assert hashlib.sha256(unit.read_bytes()).hexdigest()==inv.PIN
 b=blocks(unit);labels=list(b);g={pc:inv.describe(body,labels[i+1]if i+1<len(labels)else None)for i,(pc,body)in enumerate(b.items())}
 table=original_table(boot);sub=inv.subtype_table(boot)
 primary={op:cfg(t,g,b)for op,t in enumerate(table)}
 secondary={i+1:cfg(t,g,b)for i,t in enumerate(sub)}
 return primary,secondary,g,b
def main():
 p=argparse.ArgumentParser();p.add_argument('trace',type=Path);p.add_argument('--unit',type=Path,required=True);p.add_argument('--boot',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 primary,secondary,g,b=inventory(a.unit,a.boot);q,rows=parse_trace(a.trace);hist=collections.Counter();reasons=collections.Counter();observed=set()
 for pc,(w,n,changed,seq,other)in rows.items():
  if changed:continue
  op=w>>24;c,reason=(secondary.get((w>>12)&15,(None,'unknown subtype'))if op==66 else primary[op])
  if c:hist[c['words']]+=n;observed.add((op,(w>>12)&15 if op==66 else 0))
  else:reasons[reason]+=n
 summary={'diagnostic_only':True,'eligible_primary':sum(c is not None for c,_ in primary.values()),'eligible_secondary':sum(c is not None for c,_ in secondary.values()),'observed_eligible_op_subtypes':len(observed),'actual_original_vm_words':q[0],'observed_eligible_visits_by_width':dict(hist),'eligible_observed_pct':100*sum(hist.values())/q[0],'unresolved_observed_reasons':dict(reasons),'note':'Closed original CFG candidates; actual successor edges, source binding and native replay still required.'}
 a.out.write_text(json.dumps({'summary':summary,'private_primary':{str(k):v for k,v in primary.items()},'private_secondary':{str(k):v for k,v in secondary.items()}},indent=2));print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
