"""Recompile original private 52-byte material record read sites to live bounded spans."""
from pathlib import Path
import re,sys,json,hashlib
p=Path(sys.argv[1]);q=Path(sys.argv[2]);s=p.read_text()
sig='void recomp_unit_0031_entry(Runtime &rt, AllegrexContext &ctx, std::uint16_t direct_entry_id, GuestMemory::AotFastView &aot_mem_ref) {'
a=s.index('L_08880928:\n');b=s.index('L_088817B0:\n',a)
root=s[a:b];labels=re.findall(r'(?m)^L_([0-9A-F]{8}):',root)
assert len(labels)==211
assert 'ctx.gpr[22] = (ctx.gpr[5] | 0u);' in root and 'ctx.gpr[19] = (ctx.gpr[6] | 0u);' in root
for pc in ['08880FAC','08881728']:
 block=re.split(r'(?m)^L_',root.split('L_'+pc+':\n',1)[1],1)[0];assert 'ctx.gpr[22] = (ctx.gpr[22] + static_cast<std::uint32_t>(52));' in block
assert 'ctx.gpr[29] = (ctx.gpr[29] + static_cast<std::uint32_t>(-144));' in root
rule=re.compile(r'aot_mem\.aot_load(8|16|32)\(ctx\.gpr\[(16|22)\](?: \+ static_cast<std::uint32_t>\((\d+)\))?\)')
changes=[]
def replacement(m):
 w=int(m[1])//8;off=int(m[3]or 0)
 if off+w>52 or off%w:return m[0]
 new=f'material1117.load<{w}u,{off}u>(aot_mem,ctx.gpr[{m[2]}],[&](){{return {m[0]};}})'
 changes.append((new,m[0]));return new
t=rule.sub(replacement,root);assert len(changes)==50
old='aot_mem.aot_load32(ctx.gpr[5] + static_cast<std::uint32_t>(48))'
entry_end=t.index('L_0888099C:')
assert t[:entry_end].count(old)==1
new=f'material1117.load<4u,48u>(aot_mem,ctx.gpr[5],[&](){{return {old};}})'
t=t[:entry_end].replace(old,new)+t[entry_end:];changes.append((new,old))
t=t.replace('L_08880928:\n','L_08880928:\n    material1117.root(ctx.gpr[5],ctx.gpr[6]);\n',1)
t=t.replace('L_08881770:\n','L_08881770:\n    material1117.finish();\n',1)
inv=t.replace('    material1117.root(ctx.gpr[5],ctx.gpr[6]);\n','',1).replace('    material1117.finish();\n','',1)
for new,old in reversed(changes):inv=inv.replace(new,old,1)
assert inv==root
out=s[:a]+t+s[b:];assert out.count(sig)==1
out=out.replace(sig,sig+'\n    psp::v1117::Cache<GuestMemory::AotFastView> material1117;',1)
inc='#include "psprecomp/runtime.hpp"';assert out.count(inc)==1
out=out.replace(inc,inc+'\n#include "psp_material_span_v1117.hpp"',1)
q.write_text(out)
print(json.dumps({'root_blocks':len(labels),'sites':len(changes),'exact_inverse':True,'source_sha256':hashlib.sha256(s.encode()).hexdigest()}))
