"""Index actual relocated pointers near original StratWad metadata and
cross-check live VM source words. Pointer targets are candidate partition
boundaries, not inferred function starts. Read owner-local FileInfo only.
"""
from __future__ import annotations
import argparse,bisect,collections,json,struct,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from inspect_stratwad import blocks,sha,u32,aligned_inside
def main():
    p=argparse.ArgumentParser();p.add_argument('index',type=Path);p.add_argument('matches',type=Path)
    p.add_argument('resources',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
    index=json.loads(a.index.read_text())['private_index']
    matched=json.loads(a.matches.read_text())['private_matches'];known=collections.defaultdict(set)
    for locations in matched.values():
        for loc in locations:
            if loc['role']=='primary':known[loc['archive']].update(loc['offset']+4*i for i in range(4))
    results=[];totals=collections.Counter();distance=collections.Counter()
    for ar in index:
        if ar['status']!='structural_candidate':continue
        fi,rel,rel_sha=blocks(a.resources/ar['archive'],decode_block)
        assert sha(fi)==ar['file_info_sha256'] and rel_sha==ar['relocation_sha256']
        primary=ar['ranges'][0];start=primary['offset'];end=start+primary['bytes']
        h=struct.unpack_from('<18I',fi,ar['root_offset']);desc_end=h[13]
        if not aligned_inside(desc_end,len(fi)) or desc_end<end:
            results.append({'archive':ar['archive'],'status':'unbounded_descriptor_candidate'});continue
        # Exclude the token immediately after a high-bit special relocation
        # tag. The remaining aligned offsets are still candidates until
        # independently corroborated against original code/metadata.
        sites={x for i,x in enumerate(rel) if aligned_inside(x,len(fi)-3) and (i==0 or rel[i-1]>>31==0)}
        pointers=[]
        for s in sorted(sites):
            if end<=s<desc_end:
                target=u32(fi,s)
                if start<=target<end and target%4==0:pointers.append((s,target))
        boundaries=sorted({start,end}|{v for _,v in pointers})
        known_pcs=known[ar['archive']]
        parts=collections.defaultdict(set)
        for offset in known_pcs:
            assert start<=offset<end and offset%4==0
            i=bisect.bisect_right(boundaries,offset)-1
            assert 0<=i<len(boundaries)-1
            parts[i].add(offset)
        targets={v for _,v in pointers}
        for i,pcs in parts.items():distance[min(pcs)-boundaries[i]]+=1
        totals.update({'archives':1,'pointer_sites':len(pointers),'unique_pointer_targets':len(targets),
            'candidate_partitions':len(boundaries)-1,'source_code_covered_partitions':len(parts),
            'source_matched_offsets':len(known_pcs),'exact_matched_pointer_targets':len(targets&known_pcs)})
        results.append({'archive':ar['archive'],'status':'bounded_descriptor_candidate','descriptor_offset':end,
          'descriptor_bytes':desc_end-end,'pointer_sites':len(pointers),'pointer_targets':len(targets),
          'candidate_partitions':len(boundaries)-1,'live_matched_offsets':len(known_pcs),
          'exact_matched_pointer_targets':len(targets&known_pcs),
          'private_code_partitions':[{'start':boundaries[i],'end':boundaries[i+1],'matched_offsets':len(pcs),
           'first_matched_offset':min(pcs),'last_matched_offset':max(pcs)}for i,pcs in sorted(parts.items())]})
    summary={'diagnostic_only':True,**dict(totals),'nearest_boundary_distance_most_common':distance.most_common(12),
      'note':'Counts across source archives may include duplicate scripts; pointer targets are structural candidates, not proven VM function entry addresses.'}
    a.out.write_text(json.dumps({'summary':summary,'private_index':results},indent=2));print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
