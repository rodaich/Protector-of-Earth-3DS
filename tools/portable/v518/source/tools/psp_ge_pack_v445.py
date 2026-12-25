from pathlib import Path
from psp_stable_generated_v518 import stable_text,stable_bytes
import argparse,hashlib,json,re
PIN='1af2c367807e91ceca4a336148d1d35249780c2b4f08c7923475406996778e6e'
SPECS={'088C960C':(12,3,0),'088C96B0':(12,3,1),'088C9768':(16,4,0),'088C983C':(12,3,1)}
def rewrite(s):
 assert hashlib.sha256(s.encode()).hexdigest()==PIN
 insertions=[]
 for pc,(n,g,load) in SPECS.items():
  m=re.search(r'(?m)^L_'+pc+r':\n(.*?)(?=^L_|\nvoid recomp_)',s,re.M|re.S)
  assert m,pc
  body=m[1];lines=[x.strip() for x in body.splitlines() if x.strip() and not x.strip().startswith('//')]
  head_index=1 if load else 0
  header=int(re.fullmatch(r'ctx\.gpr\[8\] = \((\d+)u << 16u\);',lines[head_index])[1])
  opcode=int(re.fullmatch(r'ctx\.gpr\[8\] = \((\d+)u << 16u\);',lines[head_index+2])[1])
  expected=[]
  if load:expected.append('ctx.gpr[2] = (aot_mem.aot_load32(ctx.gpr[4] + static_cast<std::uint32_t>(8)));')
  expected+= [f'ctx.gpr[8] = ({header}u << 16u);','aot_mem.aot_store32(ctx.gpr[2] + static_cast<std::uint32_t>(0), ctx.gpr[8]);']
  for i in range(0,n,g):
   expected += [f'ctx.gpr[{8+j}] = ({opcode}u << 16u);' for j in range(g)]
   expected += [f'ctx.gpr[{8+j}] = (rt.memory().aot_load_word_right(ctx.gpr[6] + static_cast<std::uint32_t>({1+16*(i//g)+4*j}), ctx.gpr[{8+j}]));' for j in range(g)]
   expected += [f'aot_mem.aot_store32(ctx.gpr[2] + static_cast<std::uint32_t>({4+4*(i+j)}), ctx.gpr[{8+j}]);' for j in range(g)]
  expected += [f'ctx.gpr[2] = (ctx.gpr[2] + static_cast<std::uint32_t>({(n+1)*4}));','goto L_088C96A8;']
  assert lines==expected,(pc, [(i,x,y) for i,(x,y) in enumerate(zip(lines,expected)) if x!=y][:3],len(lines),len(expected))
  ins=f'    if (psp::v445::pack<{n}u,{g}u,0x{header<<16:08x}u,0x{opcode<<16:08x}u,{"true" if load else "false"}>(ctx,aot_mem,[&](std::uint32_t a,std::uint32_t x){{return rt.memory().aot_load_word_right(a,x);}})) goto L_088C96A8;\n'
  insertions.append((m.start(1),ins))
 t=s
 for pos,ins in reversed(insertions):t=t[:pos]+ins+t[pos:]
 anchor='#include "psprecomp/runtime.hpp"';add=anchor+'\n#include "psp_ge_pack_v445.hpp"'
 assert t.count(anchor)==1;t=t.replace(anchor,add,1)
 inv=t.replace(add,anchor,1)
 for _,ins in insertions:assert inv.count(ins)==1;inv=inv.replace(ins,'',1)
 assert inv==s
 return t
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--out',type=Path,required=True);p.add_argument('sources',nargs='+',type=Path);a=p.parse_args();paths=[];seen=0
 for f in a.sources:
  if f.name!='generated_unit_0049.cpp':paths.append(str(f));continue
  text=rewrite(f.read_text());a.out.mkdir(parents=True,exist_ok=True);dst=a.out/f.name;stable_text(dst,text);paths.append(str(dst));seen+=1
 assert seen==1
 print(json.dumps({'paths':paths,'sites':len(SPECS),'words':sum(x[0] for x in SPECS.values())}))
