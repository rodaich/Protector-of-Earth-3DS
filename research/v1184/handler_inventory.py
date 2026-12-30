"""Conservative bytecode-width/control-flow inventory of the original VM.
Analyze ONLY locally generated original Allegrex handlers and owner-local
jump table. A fixed linear result is a candidate instruction length, not
permission to replace a handler or assert all file-info words are code.
"""
from __future__ import annotations
import argparse,collections,hashlib,json,re,struct,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'v1180'))
from plan_clusters import original_table,blocks
from match_live_pc import parse_trace
PIN='8403261103d886715ec7a4f5397a116b984e8ab46fbf9ecfb1587497750e4ac8'
NEXT={'08847920','088478C0'}
CHANGE=re.compile(r'^\s*v190_cache\.value1\s*=\s*(.*);\s*$',re.M)
INC=re.compile(r'^\(v190_cache\.value1 \+ static_cast<std::uint32_t>\((4|8|12|16|20|24|28|32)\)\)$')
EDGE=re.compile(r'goto L_([0-9A-F]{8});')
CONST_BRANCH=re.compile(r'\{ const bool branch_taken = 0u (==|!=) 0u;[\s\S]*?if \(branch_taken\) \{\s*goto L_([0-9A-F]{8});\s*\}\s*goto L_([0-9A-F]{8});\s*\}\s*$')
def describe(body,nextlabel):
    if re.search(r'\brt\.|v190_cache\.(?:call|leave|enter)',body):return 0,(),'external'
    if re.search(r'LOCAL_DISPATCH|\bjump_target\b|\bctx\.pc\s*=',body):return 0,(),'indirect'
    if re.search(r'\breturn\b',body):return 0,(),'return'
    inc=0
    for x in CHANGE.findall(body):
        y=INC.fullmatch(x)
        if not y:return 0,(),'dynamic_pc'
        inc+=int(y[1])
    # Reject unrecognized modifications of cached original program pointer.
    if re.search(r'v190_cache\.value1\s*(?:\+=|-=|\*=?|\|=|&=|\^=|\+\+|--)',body):return 0,(),'dynamic_pc'
    edges=EDGE.findall(body)
    c=CONST_BRANCH.search(body)
    if c and len(edges)==2:edges=[c[2] if c[1]=='==' else c[3]]
    if not edges:
        if nextlabel is None:return 0,(),'unterminated'
        edges=[nextlabel]
    return inc,tuple(set(edges)),None
def analyze(target,graph,max_nodes=128):
    outcomes=set();reasons=collections.Counter();visited=set()
    def walk(pc,inc,path):
        if pc in NEXT:outcomes.add(inc);return
        if pc in path:reasons['cycle']+=1;return
        if len(visited)>=max_nodes or len(path)>=max_nodes:reasons['limit']+=1;return
        visited.add(pc)
        if pc not in graph:reasons['unknown_target']+=1;return
        step,edges,reason=graph[pc]
        if reason:reasons[reason]+=1;return
        for t in edges:walk(t,inc+step,path|{pc})
    walk(target,0,set())
    if outcomes and len(outcomes)==1 and not reasons:
        width=1+next(iter(outcomes))//4
        return {'kind':'fixed_width_candidate','words':width,'blocks':len(visited)}
    return {'kind':'unresolved','fixed_exit_increments':sorted(outcomes),'reasons':dict(reasons),'blocks':len(visited)}
def subtype_table(path):
    original_table(path);d=path.read_bytes();off=struct.unpack_from('<I',d,28)[0];sz,n=struct.unpack_from('<HH',d,42)
    va=((2191<<16)-13680)-0x08804000
    for i in range(n):
        typ,pos,v,_,size,_,_,_=struct.unpack_from('<8I',d,off+i*sz)
        if typ==1 and v<=va and va+60<=v+size:return [f'{0x08804000+x:08X}' for x in struct.unpack_from('<15I',d,pos+va-v)]
    raise ValueError('original subtype table unavailable')
def main():
    p=argparse.ArgumentParser();p.add_argument('trace',type=Path);p.add_argument('--unit',type=Path,required=True)
    p.add_argument('--boot',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
    assert hashlib.sha256(a.unit.read_bytes()).hexdigest()==PIN
    b=blocks(a.unit);labels=list(b)
    graph={pc:describe(b[pc],labels[i+1] if i+1<len(labels) else None) for i,pc in enumerate(labels)}
    table=original_table(a.boot);assert set(table)<=set(b)
    inventory={op:analyze(t,graph) for op,t in enumerate(table)}
    st=subtype_table(a.boot);inventory66={i+1:analyze(t,graph) for i,t in enumerate(st)}
    q,rows=parse_trace(a.trace);counts=collections.Counter();unresolved=collections.Counter();widths=collections.Counter()
    for _,(w,n,changed,seq,other) in rows.items():
        assert not changed
        op=w>>24;counts[op]+=n
        r=inventory[op]
        if op==66:r=inventory66.get((w>>12)&15,r)
        if r['kind']=='fixed_width_candidate':widths[r['words']]+=n
        else:
            for k in r['reasons']:unresolved[k]+=n
    summary={'diagnostic_only':True,'opcodes':len(inventory),
        'fixed_width_opcodes':sum(x['kind']=='fixed_width_candidate' for x in inventory.values()),
        'opcode66_fixed_subtypes':sum(x['kind']=='fixed_width_candidate' for x in inventory66.values()),
        'observed_words':q[0],'observed_fixed_width_visits':sum(widths.values()),
        'observed_fixed_width_pct':100*sum(widths.values())/q[0],
        'observed_word_width_histogram':dict(widths),'unresolved_visit_reasons_nonexclusive':dict(unresolved),
        'note':'Conservative static path inventory from original translated control graph. Candidate widths require source/trace corroboration and exact original native semantics.'}
    report={'summary':summary,'opcode_inventory':inventory,'subtype66_inventory':inventory66,'observed_opcode_visits':dict(counts)}
    a.out.write_text(json.dumps(report,indent=2));print(json.dumps(summary,indent=2))
if __name__=='__main__':main()
