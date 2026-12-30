"""Source-only owner-local pass sharing exact cold quad fallback across AOT units."""
import re,sys,json,hashlib
from pathlib import Path
load=re.compile(r'\{\s*const std::uint32_t vfpu_address = ([^;\n]+);\s*float vfpu_value\[4\]\{\s*std::bit_cast<float>\(aot_mem\.aot_load32\(vfpu_address \+ 0u\)\),\s*std::bit_cast<float>\(aot_mem\.aot_load32\(vfpu_address \+ 4u\)\),\s*std::bit_cast<float>\(aot_mem\.aot_load32\(vfpu_address \+ 8u\)\),\s*std::bit_cast<float>\(aot_mem\.aot_load32\(vfpu_address \+ 12u\)\)\};\s*ctx\.write_vfpu_vector_ct<(\d+)u,\s*4u>\(vfpu_value\);\s*\}')
store=re.compile(r'\{\s*float vfpu_value\[4\]\{\};\s*ctx\.read_vfpu_vector_ct<(\d+)u,\s*4u>\(vfpu_value\);\s*const std::uint32_t vfpu_address = ([^;\n]+);\s*'+r'\s*'.join(r'aot_mem\.aot_store32\(vfpu_address \+ '+str(i*4)+r'u, std::bit_cast<std::uint32_t>\(vfpu_value\['+str(i)+r'\]\)\);'for i in range(4))+r'\s*\}')
# The address is a pure scalar expression: moving its evaluation before the
# pure VFPU read has no architectural side effects. Reject everything else.
ADDR=re.compile(r'ctx\.gpr\[\d+\](?:\s*\+\s*static_cast<std::uint32_t>\(-?\d+\))?')

def outline(s):
 changes=[];counts={'load':0,'store':0,'skipped':0}
 def repl(m,kind,reg,addr):
  if not ADDR.fullmatch(addr.strip()):counts['skipped']+=1;return m[0]
  new=f'{{psp::v1125::{kind}<{reg}u>(ctx,aot_mem,{addr});}} /*cold1126:{len(changes)}*/';changes.append((new,m[0]));counts[kind]+=1;return new
 t=load.sub(lambda m:repl(m,'load',m[2],m[1]),s);t=store.sub(lambda m:repl(m,'store',m[1],m[2]),t)
 if not changes:return s,counts
 inv=t
 for new,old in reversed(changes):assert inv.count(new)==1;inv=inv.replace(new,old,1)
 assert inv==s
 inc='#include "psprecomp/runtime.hpp"';assert t.count(inc)==1
 if '#include "psp_quad_cold_v1125.hpp"' not in t:t=t.replace(inc,inc+'\n#include "psp_quad_cold_v1125.hpp"',1)
 counts['chars_removed']=len(s)-len(t);counts['original_sha256']=hashlib.sha256(s.encode()).hexdigest();counts['inverse_exact']=True
 return t,counts

if __name__=='__main__':
 src,dst=map(Path,sys.argv[1:3]);dst.mkdir(parents=True,exist_ok=True);rows={}
 for p in sorted(src.glob('generated_unit_*.cpp')):
  s=p.read_text();t,r=outline(s)
  if s!=t:(dst/p.name).write_text(t);rows[p.name]=r
 print(json.dumps({'units':rows,'count':len(rows),'loads':sum(x['load'] for x in rows.values()),'stores':sum(x['store'] for x in rows.values()),'chars_removed':sum(x['chars_removed'] for x in rows.values()),'inverse_exact':True},indent=2))
