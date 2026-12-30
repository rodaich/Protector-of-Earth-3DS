"""Bind actual stable original VM instruction windows to offline StratWad
metadata ranges. Exact aligned byte matches only; no game code exported.
Private mapping allows later code-gen at the owner's PC after validation.
"""
from __future__ import annotations
import argparse,collections,json,struct,sys
from pathlib import Path
from inspect_stratwad import blocks,sha
def parse_trace(path):
    lines=path.read_text().splitlines()
    assert lines[0]=='PSP_STRATWAD_PC_V1180'
    q=list(map(int,lines[1].split()[1:]))
    total,accepted,refused,distinct,dispatched,unpaired,missing=q
    assert total==accepted+refused and total==dispatched+missing
    rows={}
    for l in lines[2:]:
        tag,pc,w,*counts=l.split();assert tag=='K'
        pc,w=int(pc,16),int(w,16);v,c,seq,other=map(int,counts)
        assert pc not in rows and pc%4==0 and v>0 and c<=v and seq+other<=v
        rows[pc]=(w,v,c,seq,other)
    assert len(rows)==distinct and sum(x[1] for x in rows.values())==accepted
    return q,rows
def main():
    p=argparse.ArgumentParser();p.add_argument('trace',type=Path);p.add_argument('index',type=Path)
    p.add_argument('resources',type=Path);p.add_argument('--tools',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();sys.path.insert(0,str(a.tools));from inspect_r4_archive import decode_block
    q,rows=parse_trace(a.trace)
    stable={pc:r for pc,r in rows.items() if not r[2]}
    candidates=collections.defaultdict(list)
    for pc,row in stable.items():
        r=[stable.get(pc+4*i) for i in range(4)]
        if any(x is None or x[1]<5 for x in r):continue
        if any(x[3]==0 for x in r[:3]):continue
        w=[x[0] for x in r]
        if len(set(w))<3:continue
        candidates[struct.pack('<4I',*w)].append(pc)
    assert candidates,'no qualified original sequences'
    prefixes=collections.defaultdict(list)
    for pattern,pcs in candidates.items():prefixes[pattern[:4]].append((pattern,pcs))
    index=json.loads(a.index.read_text())['private_index']
    matches=collections.defaultdict(list)
    archive_hits=collections.defaultdict(set)
    matched_by_role=collections.defaultdict(set)
    for ar in index:
        if Path(ar['archive']).suffix.lower()!='.r4s' or 'file_info_sha256' not in ar:continue
        fi,_,rel_sha=blocks(a.resources/ar['archive'],decode_block)
        assert sha(fi)==ar['file_info_sha256'] and rel_sha==ar['relocation_sha256']
        ranges=ar.get('ranges',())
        for offset in range(0,len(fi)-15,4):
            for pattern,pcs in prefixes.get(fi[offset:offset+4],()):
                if fi[offset:offset+16]!=pattern:continue
                role=next((r['role'] for r in ranges if r['offset']<=offset and offset+16<=r['offset']+r['bytes']),'outside')
                archive_hits[role].add(ar['archive'])
                for pc in pcs:
                    matched_by_role[role].update(pc+4*i for i in range(4))
                    # Private exact source offset; no original words copied.
                    matches[pc].append({'archive':ar['archive'],'offset':offset,'role':role})
    range_rows=matched_by_role['primary']|matched_by_role['secondary']
    all_rows=range_rows|matched_by_role['outside']
    def visits(pcs):return sum(stable[pc][1] for pc in pcs)
    summary={'diagnostic_only':True,'total_vm_words':q[0],'refused':q[2],'unpaired_dispatch':q[5],'missing_dispatch':q[6],
     'stable_addresses':len(stable),'qualified_sequence_starts':sum(map(len,candidates.values())),
     'distinct_sequence_words':len(candidates),'matched_starts':len(matches),'matched_addresses_any':len(all_rows),
     'matched_visits_any':visits(all_rows),'matched_addresses_inside_candidate_ranges':len(range_rows),
     'matched_visits_inside_candidate_ranges':visits(range_rows),'potential_coverage_pct':100*visits(range_rows)/q[0],
     'roles':{role:{'addresses':len(pcs),'visits':visits(pcs),'archives':len(archive_hits[role])}for role,pcs in sorted(matched_by_role.items())},
     'unique_source_match_starts':sum(len(v)==1 for v in matches.values()),
     'note':'original address/word stability is observed, not a proof of immutability; matched ranges may contain mixed data; no code replacement yet'}
    a.out.write_text(json.dumps({'summary':summary,'private_matches':{f'{k:08x}':v for k,v in matches.items()}},indent=2))
    print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
