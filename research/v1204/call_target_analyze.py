"""Actual original opcode129 call targets correlated with exact owner-local
raw symbol operands after the original VM loader resolves them. No raw
symbols, targets, or game code in the summary. Data remains private.
"""
from pathlib import Path
import collections,json,re,sys
def read(p):
 ls=Path(p).read_text().splitlines();assert ls[0]=='PSP_VM_CALL_TARGET_V1204'
 q=tuple(map(int,ls[1].split()[1:]));assert q[0]==q[1]+q[2]
 rows={}
 for l in ls[2:]:
  _,pc,target,n=l.split();pc,target,n=int(pc,16),int(target,16),int(n)
  assert (pc,target)not in rows and n
  rows[pc,target]=n
 assert sum(rows.values())==q[1];return q,rows
def analyze(a,b,operand_proof,generated):
 q,r=read(a);qb,rb=read(b);assert q==qb and r==rb,'original target or return census changed'
 assert q[2]==0 and q[0]>0
 source=json.loads(Path(operand_proof).read_text())['private_operands']
 symbols=collections.defaultdict(set)
 for x in source:symbols[x['guest_pc']].add(x['raw_operand'])
 reg=set()
 for f in generated.glob('generated_unit_*.cpp'):
  reg.update(int(x,16)for x in re.findall(r'runtime\.register_function\(0x([0-9A-Fa-f]+)u,',f.read_text()))
 assert reg
 bypc=collections.defaultdict(collections.Counter);targets=collections.Counter();raw=collections.defaultdict(collections.Counter)
 for (pc,t),n in r.items():
  bypc[pc][t]+=n;targets[t]+=n
  if len(symbols[pc])==1:raw[next(iter(symbols[pc]))][t]+=n
 exact={k:v for k,v in raw.items()if len(v)==1 and next(iter(v))in reg}
 report={'diagnostic_only':True,'original_target_sequence_counts_equal':True,'actual_calls':q[0],'observed_returns':q[3],'distinct_call_pcs':len(bypc),'distinct_targets':len(targets),
 'registered_native_target_calls':sum(n for t,n in targets.items()if t in reg),'stable_call_pcs':sum(len(v)==1 for v in bypc.values()),'source_symbol_bound_pcs':sum(len(symbols[pc])==1 for pc in bypc),
 'source_symbol_bound_calls':sum(sum(v.values())for v in raw.values()),'distinct_raw_symbols':len(raw),'unique_registered_symbol_to_target':len(exact),'unique_registered_symbol_calls':sum(sum(v.values())for v in exact.values()),
 'hottest_registered_target_calls':max((n for t,n in targets.items()if t in reg),default=0),'note':'Actual original call target census; original direct-call dispatch still needs implementation and isolated proof.'}
 private={'summary':report,'private_target_counts':[{ 'target':t,'calls':n,'registered':t in reg}for t,n in targets.most_common()],
  'private_symbol_targets':[{ 'raw_symbol':sym,'targets':dict(v)}for sym,v in raw.items()]}
 return report,private
if __name__=='__main__':
 a,b,op,g,out=sys.argv[1:];report,private=analyze(a,b,op,Path(g));Path(out).write_text(json.dumps(private,indent=2));print(json.dumps(report,indent=2))
