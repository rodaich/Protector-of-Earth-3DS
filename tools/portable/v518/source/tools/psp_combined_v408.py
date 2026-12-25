"""Compose independently validated V403 exact unit31 transforms, V397.1
transactional original caller leaves and V401 exact local return lanes.
No generated game source bundled; each patch reverses to proven prior source.
"""
from pathlib import Path
from psp_stable_generated_v518 import stable_text,stable_bytes
import argparse,json,re,hashlib,sys,importlib.util
h=Path(__file__).resolve().parent
def load(name,local,installed):
 p=h.parent/local
 if not p.exists():p=h/installed
 spec=importlib.util.spec_from_file_location(name,p);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
base=load('base403','v403/forward.py','psp_forward_v403.py');leaf=load('leaf397','v397/generate.py','psp_trans_leaf_v397.py');ret=load('ret401','v401/local_returns.py','psp_local_returns_v401.py')
def add_leaf_to_base(original,t,rows,selection):
 changes=[];used=set()
 for m in leaf.bl.CALL.finditer(original):
  pc=m[4].upper();v=rows.get(pc)
  if pc not in selection or not v or not leaf.bl.certified(original,m,v[0]):continue
  old=m[0];start='    if (';end=f' && ctx.pc == 0x{m[5]}u) goto L_{m[5]};\n';assert old.startswith(start) and old.endswith(end)
  new=start+f'(psp::v397::try_leaf<{int(m[2])}u>(rt,ctx,aot_mem_ref,&v397_{pc}) || {old[len(start):-len(end)]})'+end
  assert t.count(old)==1,(pc,m[5]);t=t.replace(old,new,1);changes.append((new,old));used.add(pc)
 anchor='namespace psprecomp {\n';assert t.count(anchor)==1
 defs=''.join(leaf.helper(pc,*rows[pc]) for pc in sorted(used));t=t.replace(anchor,anchor+defs,1)
 inc='#include "psprecomp/runtime.hpp"';assert t.count(inc)==1;t=t.replace(inc,inc+'\n#include "psp_trans_leaf_v397.hpp"',1)
 inv=t.replace(inc+'\n#include "psp_trans_leaf_v397.hpp"',inc,1).replace(anchor+defs,anchor,1)
 for new,old in reversed(changes):inv=inv.replace(new,old,1)
 assert inv==base.rewrite(original)[0]
 return t,len(changes)
def add_returns(original,t,profile):
 blocks,lanes,proof=ret.analyze(original,profile);changes=[];old=t
 for pc,preds in lanes.items():
  label='L_'+pc+':\n';assert t.count(label)==1;a=t.index(label);m=re.search(r'(?m)^L_[0-9A-F]{8}:\n',t[a+len(label):]);b=a+len(label)+m.start() if m else t.index('\nvoid recomp_unit_0031(',a);region=t[a:b];assert region.count(ret.TAIL)==1
  fast='    local_pc = jump_target;\n    if (++local_transfers < 2048u) {\n        entry_id = 0u;\n        if(psp::v401::enabled){\n'
  for row in preds:fast+=f'            if(jump_target==0x{row["pc"]}u) {{entry_id={row["entry"]}u;goto L_{row["pc"]};}}\n'
  fast+='        }\n        goto LOCAL_DISPATCH;\n    }\n    ctx.pc = jump_target;\n    return;\n';new=region.replace(ret.TAIL,fast,1);changes.append((new,region));t=t[:a]+new+t[b:]
 inc='#include "psprecomp/runtime.hpp"';t=t.replace(inc,inc+'\n#include "psp_v401_mode.hpp"',1);inv=t.replace(inc+'\n#include "psp_v401_mode.hpp"',inc,1)
 for new,orig in reversed(changes):inv=inv.replace(new,orig,1)
 assert inv==old
 return t,len(lanes),sum(len(v) for v in lanes.values())
def run(sources,sel,pins,profile,out):
 rows,_=leaf.discover(sources);source_map=leaf.run(sources,sel,out/'_leaf',pins);paths=[];stats=None;leaf31=0
 for f,p in zip(sources,source_map['paths']):
  if f.name=='generated_unit_0031.cpp':
   original=f.read_text();t,stats=base.rewrite(original);t,leaf31=add_leaf_to_base(original,t,rows,sel);t,n,m=add_returns(original,t,profile);stats.update({'leaf_sites':source_map['sites'],'leaf_targets':source_map['leaves'],'leaf_sites_unit31':leaf31,'return_blocks':n,'return_targets':m});dst=out/f.name;stable_text(dst,t);paths.append(str(dst))
  elif str(f)!=p:
   dst=out/f.name;stable_bytes(dst,Path(p).read_bytes());paths.append(str(dst))
  else:paths.append(p)
 assert stats and len(paths)==len(sources);return {'paths':paths,**stats}
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--out',type=Path,required=True);p.add_argument('--selection',type=Path,required=True);p.add_argument('--pins',type=Path,required=True);p.add_argument('--profile',type=Path,required=True);p.add_argument('sources',nargs='+',type=Path);a=p.parse_args();print(json.dumps(run(a.sources,json.loads(a.selection.read_text()),json.loads(a.pins.read_text()),json.loads(a.profile.read_text()),a.out)))
