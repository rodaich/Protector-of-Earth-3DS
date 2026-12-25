"""Generate transactional inlined ordinary-RAM leaves from authorized original AOT.
Only exact direct cross-unit JAL sites and closed straight-line no-child code;
all loads before stores, no context or memory mutation until preflight complete.
Original slow/fault/observer path unchanged. No original source bundled.
"""
from pathlib import Path
from psp_stable_generated_v518 import stable_text,stable_bytes
import argparse,json,re,sys,collections,hashlib
HERE=Path(__file__).resolve().parent
sys.path[:0]=[str(HERE.parent/'v376'),str(HERE.parent/'v392')]
try: import broad_leaf as bl;from promote import parse,GPR
except ImportError: import psp_broad_leaf_v376 as bl;from psp_register_promote_v392 import parse,GPR
bl.OLD=set()
def candidate(row):
 rows=[parse(l) for l in row['core'].splitlines() if l.strip() not in ('// nop','jump_target = ctx.gpr[31];','')]
 if not rows or not all(rows) or len(rows)>48:return None
 if any(x[1] in (0,31) for x in rows):return None
 if any(x[0]=='load' and any(y[0]=='store' for y in rows[:i]) for i,x in enumerate(rows)):return None
 if any(int(v)>=32 for x in rows for v in GPR.findall(x[2]+(x[3] or ''))):return None
 return rows

def helper(pc,row,rows):
 regs=sorted({x[1] for x in rows if x[1] is not None})
 def expr(s):return GPR.sub(lambda m:'r'+m[1] if int(m[1]) in regs else m[0],s)
 out=[f'inline __attribute__((always_inline)) bool v397_{pc}(AllegrexContext& ctx,GuestMemory::AotFastView& mem) noexcept {{']
 out += ['    if(((ctx.gpr[31]&0x1fffffffu)-0x%08Xu)<%du)return false;'%(row['base'],row['span'])]
 out += [f'    std::uint32_t r{d}=ctx.gpr[{d}];' for d in regs]
 stores=[]
 for i,(kind,d,x,y,bits,cast) in enumerate(rows):
  if kind=='alu':out.append(f'    r{d}=({expr(x)});');continue
  out += [f'    const auto p{i}=mem.v394_span(({expr(x)}),{bits//8}u);if(!p{i})return false;']
  if kind=='load':out.append(f'    r{d}=({cast[0]}p{i}.load<{bits//8},0>(){cast[1]});')
  else:
   out.append(f'    const std::uint32_t v{i}=({expr(y)});');stores.append(f'    p{i}.store<{bits//8},0>(v{i});')
 out+=stores+[f'    ctx.gpr[{r}]=r{r};' for r in regs]+['    ctx.pc=ctx.gpr[31];return true;','}']
 return '\n'.join(out)+'\n'

def discover(sources):
 rows={};mapping={}
 for f in sources:
  m=re.fullmatch(r'generated_unit_(\d{4})\.cpp',f.name)
  if not m or m[1] in ('0016','0017'):continue
  s=f.read_text();mapping[f.name]=(f,s)
  for pc,row in bl.leaves(m[1],s).items():
   c=candidate(row)
   if c:rows[pc]=(row,c)
 return rows,mapping

def run(sources,select,out,pins=None):
 rows,mapping=discover(sources);
 if pins is not None:
  for f,(_,s) in mapping.items():assert hashlib.sha256(s.encode()).hexdigest()==pins[f[15:19]],(f,"original source pin")
 select={pc:rows[pc] for pc in select};uses=collections.Counter();paths=[];out.mkdir(parents=True,exist_ok=True)
 for f in sources:
  if f.name not in mapping:paths.append(str(f));continue
  s=mapping[f.name][1];local=set();repl=[]
  def replace(m):
   pc=m[4].upper();v=select.get(pc)
   if not v or not bl.certified(s,m,v[0]):return m[0]
   uses[pc]+=1;local.add(pc)
   original=m[0];start='    if (';end=f' && ctx.pc == 0x{m[5]}u) goto L_{m[5]};\n';assert original.startswith(start) and original.endswith(end)
   call=original[len(start):-len(end)]
   t=start+f'(psp::v397::try_leaf<{int(m[2])}u>(rt,ctx,aot_mem_ref,&v397_{pc}) || {call})'+end
   repl.append((t,original));return t
  t=bl.CALL.sub(replace,s)
  if not local:paths.append(str(f));continue
  anchor='namespace psprecomp {\n';assert t.count(anchor)==1
  defs=''.join(helper(pc,*select[pc]) for pc in sorted(local));t=t.replace(anchor,anchor+defs,1)
  a=t.replace(anchor+defs,anchor,1)
  for new,old in repl:a=a.replace(new,old,1)
  assert a==s,f.name
  inc='#include "psprecomp/runtime.hpp"';assert t.count(inc)==1;t=t.replace(inc,inc+'\n#include "psp_trans_leaf_v397.hpp"',1)
  dst=out/f.name;stable_text(dst,t);paths.append(str(dst))
 return {'paths':paths,'leaves':len(uses),'sites':sum(uses.values()),'by_pc':dict(uses)}
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--out',type=Path,required=True);p.add_argument('--selection',type=Path,required=True);p.add_argument('--pins',type=Path,required=True);p.add_argument('sources',nargs='+',type=Path);a=p.parse_args();print(json.dumps(run(a.sources,json.loads(a.selection.read_text()),a.out,json.loads(a.pins.read_text()))))
