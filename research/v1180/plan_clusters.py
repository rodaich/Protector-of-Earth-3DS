"""Plan source-backed native VM runs without emitting or publishing game code.
Uses original local ELF jump-table identity and locally generated AOT handlers;
retains only syntactically closed straight-line paths with an original next.
This is an analysis gate, not proof a runtime fused execution is safe.
"""
from __future__ import annotations
import argparse,collections,hashlib,json,re,struct
from pathlib import Path
from match_live_pc import parse_trace
BOOT='054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee'
BASE=0x08804000
LABEL=re.compile(r'(?m)^L_([0-9A-F]{8}):$')
EDGE=re.compile(r'goto L_([0-9A-F]{8});')
NEXT='08847920'
def original_table(path):
    b=path.read_bytes();assert hashlib.sha256(b).hexdigest()==BOOT
    off=struct.unpack_from('<I',b,28)[0];size,n=struct.unpack_from('<HH',b,42);va=0x088ec690-BASE
    for i in range(n):
        typ,pos,addr,_,filesz,_,_,_=struct.unpack_from('<8I',b,off+i*size)
        if typ==1 and addr<=va and va+1024<=addr+filesz:return [f'{BASE+x:08X}' for x in struct.unpack_from('<256I',b,pos+va-addr)]
    raise ValueError('original table not found')
def blocks(unit):
    s=unit.read_text();a=s.index('static void v174_merged_entry(');b=s.index('\nvoid recomp_unit_0016_entry(',a)
    s=s[a:b];m=list(LABEL.finditer(s))
    return {r[1]:s[r.end():m[i+1].start() if i+1<len(m) else len(s)] for i,r in enumerate(m)}
def eligible(body):
    # Allow original generated memory loads/stores and pure scalar ops.
    # Reject external observers, helper calls, indirect transfers, returns,
    # unresolved control, and internal cycles (constant-true dead arm only).
    if not body or re.search(r'\brt\.|\breturn\b|LOCAL_DISPATCH|v190_cache\.(?:call|leave)|ctx\.\w+\s*(?:<[^>]+>)?\(',body):return False
    if body.count('{')!=body.count('}'):return False
    # Require no native function calls other than generated AOT memory methods
    # and standard integer casts; any other call will require explicit proof.
    calls=re.findall(r'\b([A-Za-z_][A-Za-z0-9_.]*(?:::[A-Za-z0-9_]+)*)\s*\(',body)
    allowed={'if','static_cast','aot_mem.aot_load8','aot_mem.aot_load16','aot_mem.aot_load32','aot_mem.aot_store8','aot_mem.aot_store16','aot_mem.aot_store32'}
    if any(c not in allowed for c in calls):return False
    return bool(re.search(r'goto L_08847920;\s*$',body) and len(EDGE.findall(body))==1 or
       re.search(r'\{ const bool branch_taken = 0u == 0u;[\s\S]*?if \(branch_taken\) \{\s*goto L_08847920;\s*\}\s*goto L_[0-9A-F]{8};\s*\}\s*$',body))
def main():
    p=argparse.ArgumentParser();p.add_argument('trace',type=Path);p.add_argument('matches',type=Path)
    p.add_argument('--boot',type=Path,required=True);p.add_argument('--unit',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();q,r=parse_trace(a.trace);stable={k:v for k,v in r.items() if v[2]==0}
    table=original_table(a.boot);b=blocks(a.unit);assert set(table)<=set(b)
    ok={op for op,target in enumerate(table) if eligible(b[target])}
    m=json.loads(a.matches.read_text())['private_matches']
    source_pcs=set();bases=collections.defaultdict(set)
    for k,locs in m.items():
        pc=int(k,16)
        for loc in locs:
            if loc['role'] not in ('primary','secondary'):continue
            pcs={pc+4*i for i in range(4)}
            assert pcs<=set(stable)
            source_pcs.update(pcs)
            bases[(loc['archive'],loc['role'],pc-loc['offset'])].update(pcs)
    def visits(pcs):return sum(stable[pc][1] for pc in pcs)
    # Coherent source relocation groups: useful candidates, never select a
    # single archive purely because it shares duplicate script words.
    ranked=sorted(((len(pcs),visits(pcs),k) for k,pcs in bases.items()),reverse=True)
    closed={pc for pc in source_pcs if stable[pc][0]>>24 in ok}
    runs=[];run=[]
    for pc in sorted(closed):
        if run and (pc!=run[-1]+4 or not stable[run[-1]][3]):
            if len(run)>=2:runs.append(run)
            run=[]
        run.append(pc)
    if len(run)>=2:runs.append(run)
    grouped=set(pc for run in runs for pc in run)
    lengths=collections.Counter(len(run) for run in runs)
    # Minimum observed consecutive edge counts, not runtime-executable count.
    potential_edges=sum(min(stable[pc][3],stable[pc+4][1]) for run in runs for pc in run[:-1])
    summary={'diagnostic_only':True,'total_words':q[0],'closed_opcode_count':len(ok),
      'source_matched_addresses':len(source_pcs),'source_matched_visits':visits(source_pcs),
      'source_matched_closed_addresses':len(closed),'source_matched_closed_visits':visits(closed),
      'closed_sequential_runs':len(runs),'longest_run':max(map(len,runs),default=0),
      'multiword_covered_addresses':len(grouped),'multiword_observed_visits':visits(grouped),
      'observed_sequential_edge_upper_bound':potential_edges,
      'potential_multicluster_visit_pct':100*visits(grouped)/q[0],
      'coherent_relocation_groups':len(bases),'max_group_addresses':ranked[0][0] if ranked else 0,
      'max_group_visits':ranked[0][1] if ranked else 0,'length_histogram':dict(lengths),
      'note':'Potential only. Actual native fusion needs original code/dispatch/state identity, guest transfer budget, memory alias guards, fallback and exact original replay.'}
    private={'summary':summary,'private_runs':[[f'{x:08x}' for x in run] for run in runs],
      'private_relocation_groups':[{'addresses':n,'visits':v,'archive':k[0],'role':k[1],'delta':k[2]} for n,v,k in ranked[:100]]}
    a.out.write_text(json.dumps(private,indent=2));print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
