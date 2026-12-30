"""Verify current original VM entry/next-PC observations against exact
owner-local source mappings and independent structural record boundaries.
Private source identities and words never exported in the public summary.
"""
from __future__ import annotations
import argparse,bisect,collections,json,subprocess,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from inspect_stratwad import blocks,sha,u32
from match_live_pc import parse_trace as prior_trace
def parse(path):
 ls=path.read_text().splitlines();assert ls[0]=='PSP_VM_ENTRY_DELTA_V1189'
 q=list(map(int,ls[1].split()[1:]));total,accept,refused,dispatches,unpaired,missing=q
 assert total==accept+refused and total==dispatches+missing
 rows={};entries={};i=2
 while i<len(ls) and ls[i].startswith('K '):
  _,pc,w,vis,changed,d4,d8,d12,other,nxt,diff=ls[i].split()
  pc,w,nxt=int(pc,16),int(w,16),int(nxt,16);vis,changed,d4,d8,d12,other,diff=map(int,(vis,changed,d4,d8,d12,other,diff))
  assert pc not in rows and changed<=vis and d4+d8+d12+other<=vis and diff<=d4+d8+d12+other
  rows[pc]=(w,vis,changed,d4,d8,d12,other,nxt,diff);i+=1
 assert sum(x[1]for x in rows.values())==accept
 _,*e=ls[i].split();assert ls[i].startswith('E ');e=list(map(int,e));markers,ecalls,eref,finalized,orphan=e
 assert markers==ecalls+orphan
 for l in ls[i+1:]:
  _,pc,w,c,changed,m,words=l.split();assert l.startswith('M ')
  pc,w=int(pc,16),int(w,16);c,changed,m,words=map(int,(c,changed,m,words))
  assert pc not in entries and changed<=c and m<=words
  entries[pc]=(w,c,changed,m,words)
 assert sum(x[1]for x in entries.values())+eref==ecalls
 return q,rows,e,entries
def main():
 p=argparse.ArgumentParser();p.add_argument('trace',type=Path);p.add_argument('prior',type=Path)
 p.add_argument('regions',type=Path);p.add_argument('records',type=Path);p.add_argument('widths',type=Path)
 p.add_argument('resources',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 q,rows,e,entries=parse(a.trace);oldq,old=prior_trace(a.prior)
 assert q[0]==oldq[0] and set(rows)==set(old)
 for pc,r in rows.items():assert r[:3]==old[pc][:3],(pc,'original PC/word/visits drift')
 sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
 rec=json.loads(a.records.read_text())['private_records'];rec={x['archive']:x for x in rec}
 boundaries={n:sorted((z['start'],z['end_exclusive'],z['raw_record_sha256']) for z in d['records'] if not z['overlaps_other_candidate']) for n,d in rec.items()}
 starts={n:[x[0] for x in b] for n,b in boundaries.items()}
 live=json.loads(a.regions.read_text())['private_regions'];entrypcs=sorted(entries)
 mapped=collections.defaultdict(set);inside=set();cache={};rec_hashes=set()
 for r in live:
  name=r['archive'];s,end,off=r['guest_start'],r['guest_end_exclusive'],r['file_info_offset']
  bal=boundaries.get(name,());ss=starts.get(name,())
  if not bal:continue
  i=bisect.bisect_right(ss,off)-1
  for pc in range(s,end,4):
   src=off+pc-s
   while i+1<len(bal) and bal[i+1][0]<=src:i+=1
   if i<0:continue
   lo,hi,dig=bal[i]
   if not lo<=src<hi:continue
   inside.add(pc)
   if pc not in entries or entries[pc][2]:continue
   if name not in cache:
    fi,_,_=blocks(a.resources/name,decode_block);assert sha(fi)==r['file_info_sha256']==rec[name]['file_info_sha256'];cache[name]=fi
   if u32(cache[name],src)!=entries[pc][0]:continue
   mapped[pc].add((name,lo,src-lo,dig));rec_hashes.add(dig)
 w=json.loads(a.widths.read_text());opmap=w['opcode_inventory'];submap=w['subtype66_inventory'];stats=collections.Counter()
 for pc in inside:
  word,vis,changed,d4,d8,d12,other,_,_=rows[pc]
  if changed:continue
  op=word>>24;r=opmap[str(op)]
  if op==66:r=submap.get(str((word>>12)&15),r)
  if r['kind']!='fixed_width_candidate':continue
  width=r['words'];total=d4+d8+d12+other;expected={1:d4,2:d8,3:d12}.get(width,0)
  stats['fixed_width_pcs']+=1;stats['fixed_width_visits']+=vis;stats['actual_successor_edges']+=total;stats['width_consistent_edges']+=expected
  if total and total==expected:stats['all_observed_edges_width_consistent_pcs']+=1;stats['consistent_pc_visits']+=vis
  if width==2:stats['exact_two_word_edges']+=d8
 summary={'diagnostic_only':True,'actual_decodes':q[0],'matched_prior_pc_word_visit_counts':True,
  'entry_markers':e[0],'entry_calls':e[1],'entry_refused':e[2],'finalized_segments':e[3],'orphan_markers':e[4],
  'distinct_entry_pcs':len(entries),'exact_record_mapped_entry_pcs':len(mapped),'exact_record_mapped_entry_calls':sum(entries[pc][1]for pc in mapped),
  'distinct_mapped_record_hashes':len(rec_hashes),'entry_relative_offset_histogram':collections.Counter(x[2]for v in mapped.values()for x in v).most_common(20),
  'transition_proof':dict(stats),'note':'Observed VM entry/segment and successor widths, not complete functions or an immutability guarantee.'}
 a.out.write_text(json.dumps({'summary':summary,'private_entry_matches':{f'{pc:08x}':sorted(v) for pc,v in mapped.items()}},indent=2));print(json.dumps(summary,indent=2))
 # Independent exact decompression destination correlation in the SAME
 # original replay; do not discard entry proof if no source load binds.
 load_trace=a.trace.parent/'v1190-load-bind.tsv'
 target=a.out.parent/'v1190-load-binding-private.json'
 binding_summary=a.out.parent/'v1190-binding-summary.json'
 if load_trace.is_file():
  with binding_summary.open('w') as out:
   rc=subprocess.run([sys.executable,str(Path(__file__).resolve().parents[1]/'v1190'/'match_bindings.py'),
    str(load_trace),str(a.records.parent/'v1180-stratwad-index-private.json'),str(a.regions),
    str(a.out),str(a.prior),str(a.resources),'--tools',str(a.tools),'--out',str(target)],stdout=out,stderr=subprocess.STDOUT).returncode
  (a.out.parent/'v1190-analysis.status').write_text(str(rc)+'\n')
 else:(a.out.parent/'v1190-analysis.status').write_text('1\n')

if __name__=='__main__':main()
