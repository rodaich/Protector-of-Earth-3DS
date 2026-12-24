from pathlib import Path
import argparse,hashlib,json
PIN='627697e43106be0a00d47b1c87121ead1dae9baf9ff1f391c641ed0cd3c03185'
def rewrite(s):
 assert hashlib.sha256(s.encode()).hexdigest()==PIN
 changes={
  '#include "psprecomp/runtime.hpp"':'#include "psprecomp/runtime.hpp"\n#include "psp_wad_probe_v474.hpp"',
  'L_0885B358:':'L_0885B358:\n    psp::v474::wad.construct(ctx.gpr[16],ctx.gpr[2],ctx.gpr[17]);',
  'L_0885B3B4:':'L_0885B3B4:\n    psp::v474::wad.request(ctx.gpr[4],ctx.gpr[5],ctx.gpr[31]);',
  'L_0885B438:':'L_0885B438:\n    psp::v474::wad.fail(ctx.gpr[16],ctx.gpr[17],ctx.gpr[20]);',
  'L_0885B4A4:':'L_0885B4A4:\n    if(psp::v474::wad.matches(ctx.gpr[16]))psp::v474::wad.remaining(ctx.gpr[16],aot_mem.aot_load32(ctx.gpr[16]+4u),aot_mem.aot_load32(ctx.gpr[16]+12u));'}
 out=s
 for a,b in changes.items():assert out.count(a)==1,a;out=out.replace(a,b,1)
 inv=out
 for a,b in reversed(tuple(changes.items())):inv=inv.replace(b,a,1)
 assert inv==s
 return out
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--out',type=Path,required=True);p.add_argument('sources',nargs='+',type=Path);a=p.parse_args()
 matches=[f for f in a.sources if f.name=='generated_unit_0021.cpp'];assert len(matches)==1
 src=matches[0];out=a.out/src.name;out.parent.mkdir(parents=True,exist_ok=True);new=rewrite(src.read_text())
 if not out.exists() or out.read_text()!=new:out.write_text(new)
 print(json.dumps({'source':str(src),'output':str(out),'hooks':4,'original_pin_valid':True}))
