from pathlib import Path
import json,re,sys
def read(path):
 text=Path(path).read_text().splitlines();assert text and text[0].startswith('V1118 mode=')
 rows=[]
 for l in text[1:]:
  r=dict(re.findall(r'(\w+)=([^\s]+)',l));assert r
  for k in ('group','calls','completed','aborted','samples','stack_ok'):r[k]=int(r[k])
  rows.append(r)
 assert len(rows)==2 and {r['group']for r in rows}=={0,1}
 return rows
a=read(sys.argv[1]);p=read(sys.argv[2])
for x,y in zip(a,p):
 assert x==y,(x,y)
 assert x['calls']>0 and x['calls']==x['completed']+x['aborted'] and x['samples']>0 and x['stack_ok']>0
print(json.dumps({'baseline':a,'clone':p,'exact_sampled_architectural_state_and_stack':True,'scope':'Exact original local return boundary sampled state; original full gameplay parity validated separately. Not FPS proof.'},indent=2))
