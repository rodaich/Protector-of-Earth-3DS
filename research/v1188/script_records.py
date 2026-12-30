"""Recover exact candidate original StratWad script record boundaries.
The second original u32 header field, when multiplied by four, must land
exactly on another independently relocated descriptor pointer target (or
the end of the verified primary range). The first field is only a bounded
header candidate, not an asserted local-count semantic. No script bytes
or audio streams are exported.
"""
from __future__ import annotations
import argparse,bisect,collections,json,struct,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from inspect_stratwad import blocks,sha,u32,aligned_inside
def main():
 p=argparse.ArgumentParser();p.add_argument('index',type=Path);p.add_argument('matches',type=Path)
 p.add_argument('resources',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
 idx=json.loads(a.index.read_text())['private_index'];raw_matches=json.loads(a.matches.read_text())['private_matches']
 known=collections.defaultdict(set)
 for locations in raw_matches.values():
  for loc in locations:
   if loc['role']=='primary':known[loc['archive']].update(loc['offset']+4*i for i in range(4))
 totals=collections.Counter();dedup=collections.Counter();records=[]
 for ar in idx:
  if ar['status']!='structural_candidate':continue
  fi,rel,rel_sha=blocks(a.resources/ar['archive'],decode_block)
  assert sha(fi)==ar['file_info_sha256']and rel_sha==ar['relocation_sha256']
  primary=ar['ranges'][0];start=primary['offset'];end=start+primary['bytes']
  root=ar['root_offset'];h=struct.unpack_from('<18I',fi,root);de=h[13]
  if not aligned_inside(de,len(fi)) or de<end:totals['unbounded_descriptor_archives']+=1;continue
  sites=collections.defaultdict(list)
  for i,s in enumerate(rel):
   if aligned_inside(s,len(fi)-3)and end<=s<de and (i==0 or rel[i-1]>>31==0):
    v=u32(fi,s)
    if start<=v<end and v%4==0:sites[v].append(s)
  edges=set(sites)|{end};candidates=[]
  for pc in sorted(sites):
   if pc+8>end:continue
   f0,words=struct.unpack_from('<2I',fi,pc)
   if not (1<=f0<=512 and 4<=words<=(end-pc)//4):continue
   totals['bounded_header_candidates']+=1
   finish=pc+4*words
   if finish not in edges:
    totals['length_boundary_rejected']+=1
    if finish+8 in edges:totals['alternate_plus8_hint']+=1
    continue
   candidates.append([pc,finish,f0,words])
  overlap=set()
  # Do not infer unique non-overlap for nested candidate records.
  for i,c in enumerate(candidates):
   for j in range(i-1,-1,-1):
    if candidates[j][1]<=c[0]:continue
    overlap.update((i,j))
  pcs=sorted(known[ar['archive']]);covered=set();strong=set()
  out=[]
  for i,(s,e,f0,words) in enumerate(candidates):
   lo=bisect.bisect_left(pcs,s);hi=bisect.bisect_left(pcs,e);matched=pcs[lo:hi]
   covered.update(matched)
   if i not in overlap:strong.update(matched)
   dig=sha(fi[s:e]);dedup[dig]+=1
   totals['record_words']+=words
   out.append({'start':s,'end_exclusive':e,'words':words,'header_field0':f0,'raw_record_sha256':dig,
     'relocated_descriptor_refs':len(sites[s]),'overlaps_other_candidate':i in overlap,'source_matched_offsets':len(matched)})
  totals.update({'archives':1,'archives_with_records':bool(candidates),'records':len(candidates),
    'overlapping_records':len(overlap),'records_with_live_matches':sum(x['source_matched_offsets']>0 for x in out),
    'source_matched_offsets':len(pcs),'covered_source_offsets':len(covered),'nonoverlap_covered_source_offsets':len(strong)})
  records.append({'archive':ar['archive'],'file_info_sha256':ar['file_info_sha256'],'records':out})
 summary={'diagnostic_only':True,**dict(totals),'distinct_exact_raw_record_hashes':len(dedup),
    'repeated_exact_raw_record_instances':sum(x-1 for x in dedup.values()),
    'source_offset_record_coverage_pct':100*totals['covered_source_offsets']/max(1,totals['source_matched_offsets']),
    'note':'Structural length and independent relocated boundary evidence. Exact raw record hash deduplicates unchanged bytes only, not relocated semantic equivalence. Records may mix metadata, constants, and executable words; no complete control-flow proof.'}
 a.out.write_text(json.dumps({'summary':summary,'private_records':records},indent=2));print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
