from pathlib import Path
import re,json,sys
def read(p):
 s=Path(p).read_text().strip();assert s.startswith('V1121 ')
 d=dict(re.findall(r'(\w+)=([^\s]+)',s))
 for k in ('mode','calls','complete','abort','samples','stack_ok'):d[k]=int(d[k])
 return d
a,p=map(read,sys.argv[1:3]);assert a.pop('mode')==1 and p.pop('mode')==2
assert a==p,(a,p)
assert a['calls']>0 and a['calls']==a['complete']+a['abort'] and a['samples']>0 and a['stack_ok']>0
print(json.dumps({'original':a,'split':p,'exact_sampled_root_architecture_and_stack':True,'scope':'Root and all local child subroutines; actual original full replay validated independently.'},indent=2))
