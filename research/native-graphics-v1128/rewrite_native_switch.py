"""Split exact original owner-local graphics routine DAG into native C++ functions.
Local transfer budget preserved, unknown dispatch returns to the containing unit.
No original game code is packaged."""
from pathlib import Path
import re,sys,json,hashlib
p,q=map(Path,sys.argv[1:3]);s=p.read_text()
sig='void recomp_unit_0031_entry(Runtime &rt, AllegrexContext &ctx, std::uint16_t direct_entry_id, GuestMemory::AotFastView &aot_mem_ref) {'
lo=s.index(sig);hi=s.index('\nvoid recomp_unit_0031(',lo);body=s[lo:hi]
m=list(re.finditer(r'(?m)^L_([0-9A-F]{8}):\n',body));order=[x[1]for x in m]
blocks={x[1]:(body[x.end():m[i+1].start()]if i+1<len(m)else body[x.end():].removesuffix('}\n'))for i,x in enumerate(m)}
call=re.compile(r'(ctx\.gpr\[31\] = \(0x([0-9A-F]{8})u\);\n(?:[^\n]*\n){0,2}?)(\s*goto L_([0-9A-F]{8});)')
tail=re.compile(r'    local_pc = jump_target;\n    if \(\+\+local_transfers < 2048u\) \{(?: entry_id = 0u; goto LOCAL_DISPATCH; \}|\n        entry_id = 0u;\n        if\(psp::v401::enabled\)\{\n(?:            if\(jump_target==0x[0-9A-F]{8}u\) \{entry_id=\d+u;goto L_[0-9A-F]{8};\}\n)+        \}\n        goto LOCAL_DISPATCH;\n    \})\n    ctx.pc = jump_target;\n    return;')
edges={};children={};returns=set()
for i,pc in enumerate(order):
 t=blocks[pc];g=set(re.findall(r'goto L_([0-9A-F]{8});',t));assert g<=set(blocks)
 children[pc]=[]
 for c in call.finditer(t):
  ret,target=c[2],c[4];assert ret in blocks and target in blocks and target in g
  g.discard(target);g.add(ret);children[pc].append(target)
 if 'jump_target = ctx.gpr[31];'in t and tail.search(t):returns.add(pc)
 if pc in returns:g=set() # exact return or original dynamic dispatch
 else:
  lines=t.rstrip().splitlines();last=lines[-1].strip()
  terminal=last=='return;' or bool(re.fullmatch(r'goto L_[0-9A-F]{8};',last))
  if last=='}'and len(lines)>1 and re.fullmatch(r'\s*(?:goto L_[0-9A-F]{8};|return;)',lines[-2]):
   depth=0;opening=None
   for line in reversed(lines):
    depth+=line.count('}')-line.count('{')
    if depth==0:opening=line.strip();break
   terminal=bool(opening and opening.startswith('{'))
  if not terminal and i+1<len(order):g.add(order[i+1])
 edges[pc]=g
# Runtime census on the exact original replay found the computed switch at
# 088819D4 goes to these two original labels. Preserve every other target's
# existing dispatcher fallback; do not assume the jump table is immutable.
assert '088819D4' in edges and all(x in blocks for x in ('088819EC','08881B24'))
edges['088819D4'].update(('088819EC','08881B24'))
regions={};visiting=set()
def region(target):
 if target in regions:return
 assert target not in visiting,'local recursion'
 visiting.add(target);seen=set();todo=[target]
 while todo:
  pc=todo.pop()
  if pc in seen:continue
  seen.add(pc);todo.extend(edges[pc]-seen)
 assert len(seen)<=211 and any(x in returns for x in seen)
 callees={c for x in seen for c in children[x]}
 for c in sorted(callees):region(c)
 regions[target]=([x for x in order if x in seen],callees)
 visiting.remove(target)
root='08880928';region(root);assert len(regions[root][0])==211 and len(regions)==11,(len(regions[root][0]),len(regions))
helpers=[];report=[]
for target,(region_list,callees)in regions.items():
 name='v1121_fn_'+target
 raw=''.join('L_'+pc+':\n'+blocks[pc]for pc in region_list)
 # All local return lanes are replaced by exact native return/dispatch
 # decisions; existing context/guest memory writes still occur verbatim.
 nret=len(tail.findall(raw));assert nret and nret==raw.count('goto LOCAL_DISPATCH;')
 def replace_tail(m):
  before=raw.rfind('\nL_',0,m.start());label=raw[before+3:before+11] if before>=0 else ''
  if label=='088819D4':
   assert target=='088817B0' and all(x in region_list for x in ('088819EC','08881B24'))
   return "    if (++local_transfers < 2048u) {\n        if(jump_target==0x088819ECu){psp::v1128::note(0u);goto L_088819EC;}\n        if(jump_target==0x08881B24u){psp::v1128::note(1u);goto L_08881B24;}\n        return jump_target==expected?psp::v1121::Expected:psp::v1121::Dispatch;\n    }\n    ctx.pc=jump_target;\n    return psp::v1121::Exit;"
  return '    if (++local_transfers < 2048u) return jump_target==expected?psp::v1121::Expected:psp::v1121::Dispatch;\n    ctx.pc=jump_target;\n    return psp::v1121::Exit;'
 h=tail.sub(replace_tail,raw).replace('return;','return psp::v1121::Exit;')
 child_count=0
 def invoke(m):
  global child_count
  child_count+=1;ret,child=m[2],m[4];assert child in callees and ret in region_list
  return m[1]+f'''    {{ const auto result1121=v1121_fn_{child}(rt,ctx,aot_mem_ref,aot_mem,0x{ret}u,local_transfers,jump_target,material1117);
       if(result1121==psp::v1121::Expected)goto L_{ret};
       return result1121;
    }}
'''
 h=call.sub(invoke,h)
 assert set(re.findall(r'goto L_([0-9A-F]{8});',h))<=set(region_list)
 assert not re.search(r'\b(?:local_pc|entry_id)\b',h)
 assert h.count('rt.invoke_chained_')==raw.count('rt.invoke_chained_')
 helpers.append(f'static __attribute__((noinline,hot)) psp::v1121::Result {name}(Runtime&rt,AllegrexContext&ctx,GuestMemory::AotFastView&aot_mem_ref,const GuestMemory::AotFastView&aot_mem,std::uint32_t expected,std::uint32_t&local_transfers,std::uint32_t&jump_target,psp::v1117::Cache<GuestMemory::AotFastView>&material1117){{\n'+h+'    return psp::v1121::Exit;\n}\n')
 report.append({'pc':target,'blocks':len(region_list),'local_calls':child_count,'external_calls':raw.count('rt.invoke_chained_'),'return_tails':nret})
# Original root is preserved untouched except entry/return audit and explicit
# opt-in split call. Cold dynamic dispatch uses original containing unit.
anchor='L_08880928:\n';assert body.count(anchor)==1
new=anchor+'''    audit1121.begin(ctx.gpr[31]);
    if(psp::v1121::mode>=2u){
        const auto result1121=v1121_fn_08880928(rt,ctx,aot_mem_ref,aot_mem,ctx.gpr[31],local_transfers,jump_target,material1117);
        if(result1121==psp::v1121::Expected){audit1121.leave(jump_target,ctx,aot_mem);local_pc=jump_target;entry_id=0u;goto LOCAL_DISPATCH;}
        audit1121.abort();
        if(result1121==psp::v1121::Dispatch){local_pc=jump_target;entry_id=0u;goto LOCAL_DISPATCH;}
        return;
    }
'''
t=body.replace(anchor,new,1)
# Only original root tail at its original epilogue. Root can also exit
# through an external chained failure; destructor records that abort.
a=t.index('L_08881770:\n');b=t.index('L_088817B0:\n',a);old=t[a:b]
assert old.count('    local_pc = jump_target;')==1
rep=old.replace('    local_pc = jump_target;','    if(local_transfers+1u<2048u)audit1121.leave(jump_target,ctx,aot_mem);else audit1121.abort();\n    local_pc = jump_target;')
t=t[:a]+rep+t[b:]
decl='\n    psp::v1121::Audit audit1121;';t=t.replace(sig,sig+decl,1)
inv=t.replace(sig+decl,sig,1).replace(rep,old,1).replace(new,anchor,1);assert inv==body
out=s[:lo]+''.join(helpers)+t+s[hi:];inc='#include "psp_material_span_v1117.hpp"';assert out.count(inc)==1
assert out.count('psp::v1128::note(')==2
q.write_text(out.replace(inc,inc+'\n#include "psp_split_graphics_root_v1121.hpp"\n#include "psp_native_switch_v1128.hpp"',1))
print(json.dumps({'regions':report,'total_blocks':sum(r['blocks']for r in report),'local_calls':sum(r['local_calls']for r in report),'exact_original_inverse':True,'source_sha256':hashlib.sha256(s.encode()).hexdigest()}))
