"""Plan guarded native source-record blocks from the actual original replay.
Only exact strong source words in one structurally verified record and
strict one-word closed original handlers (plus already verified op66
subtype7) are eligible. No original code is distributed. This emits a
private builder planning recipe, not executable code or a measured gain.
"""
from __future__ import annotations
import argparse,bisect,collections,json,hashlib,struct,sys,re
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from plan_clusters import original_table,blocks,eligible
from match_live_pc import parse_trace
FORBIDDEN=re.compile(r"\b(?:entry_id|local_pc|jump_target|local_transfers)\b|ctx\.(?:pc|fpr|vfpu)|\bthrow\b|\bnew\b")
def strict(body):return eligible(body) and not FORBIDDEN.search(body)
def main():
 p=argparse.ArgumentParser();p.add_argument('trace',type=Path);p.add_argument('regions',type=Path);p.add_argument('records',type=Path)
 p.add_argument('widths',type=Path);p.add_argument('--boot',type=Path,required=True);p.add_argument('--unit',type=Path,required=True)
 p.add_argument('--out',type=Path,required=True);p.add_argument('--max-words',type=int,default=32);a=p.parse_args()
 q,rows=parse_trace(a.trace);stable={k:v for k,v in rows.items()if not v[2]}
 table=original_table(a.boot);handlers=blocks(a.unit);closed={op for op,t in enumerate(table)if strict(handlers[t])}
 inv=json.loads(a.widths.read_text());wi=inv['opcode_inventory'];si=inv['subtype66_inventory']
 def valid(pc):
  w=stable[pc][0];op=w>>24
  desc=wi[str(op)]
  if op==66 and ((w>>12)&15)==7:desc=si['7']
  elif op not in closed:return False
  return desc.get('kind')=='fixed_width_candidate' and desc.get('words')==1
 records={z['archive']:sorted((x['start'],x['end_exclusive'],x['raw_record_sha256'])for x in z['records']if not x['overlaps_other_candidate'])
  for z in json.loads(a.records.read_text())['private_records']}
 starts={n:[x[0]for x in v]for n,v in records.items()}
 regs=json.loads(a.regions.read_text())['private_regions']
 recipe={};native={};best_guest={};weights=collections.defaultdict(dict);covered=set()
 def seal(run,archive,offset,record):
  if len(run)<2:return
  r0,r1,rsha=record;source_start=offset
  assert r0<=source_start<source_start+4*len(run)<=r1
  w=[stable[pc][0]for pc in run]
  digest=hashlib.sha256(struct.pack('<%dI'%len(w),*w)).hexdigest()
  saved=min([stable[run[0]][1],stable[run[-1]][1]]+[stable[pc][3]for pc in run[:-1]])
  if not saved:return
  native.setdefault(digest,{'original_words_private':[f'{x:08x}'for x in w],'instructions':len(w)})
  weights[digest][run[0]]=max(weights[digest].get(run[0],0),saved)
  k=(archive,rsha,r0,source_start-r0,digest)
  recipe[k]={'archive':archive,'record_sha256':rsha,'record_start':r0,'entry_offset_in_record':source_start-r0,'native_block_key':digest,'instructions':len(w)}
  covered.update(run)
  old=best_guest.get(run[0],(0,0))
  if saved*(len(run)-1)>old[0]*(old[1]-1):best_guest[run[0]]=(saved,len(run))
 for r in regs:
  n=r['archive'];s,e,off=r['guest_start'],r['guest_end_exclusive'],r['file_info_offset']
  rs=records.get(n,());ss=starts.get(n,())
  if not rs:continue
  i=bisect.bisect_right(ss,off)-1;run=[];run_source=0;run_rec=None
  def flush():
   nonlocal run,run_rec
   if run:seal(run,n,run_source,run_rec)
   run=[];run_rec=None
  for pc in range(s,e,4):
   src=off+pc-s
   while i+1<len(rs)and rs[i+1][0]<=src:i+=1
   rec=rs[i]if i>=0 and rs[i][0]<=src<src+4<=rs[i][1]else None
   if rec is None or not valid(pc):
    flush();continue
   if run and (rec!=run_rec or len(run)>=a.max_words or not stable[run[-1]][3]):
    flush()
   if not run:run_source=src;run_rec=rec
   run.append(pc)
  flush()
 # Saved dispatch estimates overlap across distinct starts. Report the
 # upper bound separately; no claim it equals actual throughput.
 report={'diagnostic_only':True,'total_original_vm_words':q[0],'private_source_block_bindings':len(recipe),
  'distinct_native_word_sequences':len(native),'unique_observed_guest_pcs_in_blocks':len(covered),
  'observed_visits_in_blocks':sum(stable[pc][1]for pc in covered),
  'observed_visit_coverage_pct':100*sum(stable[pc][1]for pc in covered)/q[0],
  'distinct_guest_block_starts':len(best_guest),'max_instructions':max((x['instructions']for x in native.values()),default=0),
  'overlapping_observed_saved_dispatch_upper_bound':sum(v*(n-1)for v,n in best_guest.values()),
  'note':'Private planning only: exact live code/target/data-observer/transfer-budget guards and actual loader binding/native compile+replay still required.'}
 for key,descriptor in native.items():
  descriptor['observed_guest_starts']=len(weights[key])
  descriptor['observed_full_block_upper']=sum(weights[key].values())
  descriptor['observed_saved_dispatch_upper']=descriptor['observed_full_block_upper']*(descriptor['instructions']-1)
 a.out.write_text(json.dumps({'summary':report,'private_bindings':list(recipe.values()),'private_native_words':native},indent=2));print(json.dumps(report,indent=2))
if __name__=='__main__':main()
