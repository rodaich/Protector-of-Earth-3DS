"""Cross-check strong original live source PCs against exact candidate
record boundaries and conservative original opcode widths. No source words
or native original code exported. Width-two edges are potential until an
actual next-PC delta probe confirms the original transition.
"""
from __future__ import annotations
import argparse,bisect,collections,json,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from match_live_pc import parse_trace
def main():
 p=argparse.ArgumentParser();p.add_argument('trace',type=Path);p.add_argument('regions',type=Path)
 p.add_argument('records',type=Path);p.add_argument('widths',type=Path);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 q,rows=parse_trace(a.trace);stable={pc:x for pc,x in rows.items()if not x[2]}
 reg=json.loads(a.regions.read_text())['private_regions']
 rec={r['archive']:sorted((x['start'],x['end_exclusive'],x['raw_record_sha256'])for x in r['records']if not x['overlaps_other_candidate'])for r in json.loads(a.records.read_text())['private_records']}
 starts={n:[r[0]for r in rs]for n,rs in rec.items()}
 width=json.loads(a.widths.read_text());opmap=width['opcode_inventory'];submap=width['subtype66_inventory']
 def widthof(pc):
  w=stable[pc][0];op=w>>24
  r=opmap[str(op)]
  if op==66:r=submap.get(str((w>>12)&15),r)
  return r['words'] if r['kind']=='fixed_width_candidate' else None
 strong=set();covered=set();edge1=set();edge2=set();record_counts=collections.defaultdict(set)
 # Strong source offset identity remains exact for each mapped word. Do not
 # select one ambiguous archive purely because duplicate scripts match.
 for r in reg:
  name=r['archive'];s,e,offset=r['guest_start'],r['guest_end_exclusive'],r['file_info_offset']
  pcs=set(range(s,e,4));assert pcs<=set(stable);strong.update(pcs)
  rs=rec.get(name,());ss=starts.get(name,())
  if not rs:continue
  i=bisect.bisect_right(ss,offset)-1
  for pc in sorted(pcs):
   src=offset+(pc-s)
   while i+1<len(rs) and rs[i+1][0]<=src:i+=1
   if i<0:continue
   lo,hi,h=rs[i]
   if not lo<=src<hi:continue
   covered.add(pc);record_counts[h].add(pc)
   w=widthof(pc)
   if not w:continue
   nxt=pc+4*w
   # Only a single exact region can certify same displacement. For width 2,
   # the existing trace cannot distinguish +8 from other non-+4 edges.
   if nxt not in pcs or src+4*w>=hi:continue
   if w==1 and stable[pc][3]>0:edge1.add((pc,nxt))
   elif w==2 and stable[pc][4]>0:edge2.add((pc,nxt))
 fixed={pc for pc in covered if widthof(pc)}
 def visits(pcs):return sum(stable[pc][1]for pc in pcs)
 # Distinct PCs/endpoints, not sums across duplicate archive copies.
 summary={'diagnostic_only':True,'total_vm_words':q[0],'strong_source_pcs':len(strong),
  'strong_source_visits':visits(strong),'inside_verified_record_pcs':len(covered),
  'inside_verified_record_visits':visits(covered),'record_provenance_visit_pct':100*visits(covered)/q[0],
  'record_covered_fixed_width_pcs':len(fixed),'record_covered_fixed_width_visits':visits(fixed),
  'record_covered_fixed_width_visit_pct':100*visits(fixed)/q[0],
  'exact_plus4_edges':len(edge1),'plus4_observed_edge_upper_bound':sum(min(stable[x][3],stable[y][1])for x,y in edge1),
  'potential_plus8_edges_needing_actual_delta':len(edge2),'distinct_matched_record_hashes':len(record_counts),
  'note':'Exact source ranges and structural record lengths; fixed widths conservative. Plus8 transitions are not yet observed exactly. No full function/control-flow or FPS claim.'}
 a.out.write_text(json.dumps(summary,indent=2));print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
