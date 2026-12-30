"""Clone two original hot local graphics routines from SHA-checked owner-generated C++.
Preserve guest state, original memory and external call semantics; only local dispatch changes."""
from pathlib import Path
import re,sys,json,hashlib
p=Path(sys.argv[1]);q=Path(sys.argv[2]);s=p.read_text()
sig='void recomp_unit_0031_entry(Runtime &rt, AllegrexContext &ctx, std::uint16_t direct_entry_id, GuestMemory::AotFastView &aot_mem_ref) {'
assert s.count(sig)==1
lo=s.index(sig);hi=s.index('\nvoid recomp_unit_0031(',lo);body=s[lo:hi]
cases={pc:int(n)for n,pc in re.findall(r'case (\d+)u: goto L_([0-9A-F]{8});',body)}
groups=[('08882A44','08882DE0',17),('088823BC','08882974',60)]
# Both original dynamic-tail variants, with zero or more verified direct return lanes.
tail=re.compile(r'    local_pc = jump_target;\n    if \(\+\+local_transfers < 2048u\) \{(?: entry_id = 0u; goto LOCAL_DISPATCH; \}|\n        entry_id = 0u;\n        if\(psp::v401::enabled\)\{\n(?:            if\(jump_target==0x[0-9A-F]{8}u\) \{entry_id=\d+u;goto L_[0-9A-F]{8};\}\n)+        \}\n        goto LOCAL_DISPATCH;\n    \})\n    ctx.pc = jump_target;\n    return;')
helper=[];stats=[];changes=[];t=body
for i,(start,end,n)in enumerate(groups):
 a=body.index('L_'+start+':\n');b=body.index('L_'+end+':\n',a);original=body[a:b]
 labels=set(re.findall(r'(?m)^L_([0-9A-F]{8}):',original));assert len(labels)==n
 ts=list(tail.finditer(original));assert len(ts)==original.count('goto LOCAL_DISPATCH;') and ts
 # Keep every original instruction and external call expression. Replace
 # only dynamic return dispatch and native C++ return statements.
 clone=tail.sub('    if (++local_transfers < 2048u) return jump_target==expected?psp::v1118::Expected:psp::v1118::Dispatch;\n    ctx.pc=jump_target;\n    return psp::v1118::Exit;',original)
 clone=clone.replace('return;','return psp::v1118::Exit;')
 assert set(re.findall(r'goto L_([0-9A-F]{8});',clone))<=labels and not re.search(r'\b(?:local_pc|entry_id)\b',clone)
 assert original.count('rt.invoke_chained_')==clone.count('rt.invoke_chained_')
 name=f'v1118_clone_{i}'
 helper.append(f'static __attribute__((noinline,hot)) psp::v1118::Result {name}(Runtime&rt,AllegrexContext&ctx,GuestMemory::AotFastView&aot_mem_ref,const GuestMemory::AotFastView&aot_mem,std::uint32_t expected,std::uint32_t&local_transfers,std::uint32_t&jump_target){{\n'+clone+'    return psp::v1118::Exit;\n}\n')
 # Original A path audit at every original tail. Actual target comparison
 # is before dispatch, identical architectural boundary to clone return.
 orig_a=tail.sub(lambda x:'    if(local_transfers+1u<2048u)audit1118.leave(jump_target,ctx,aot_mem);else audit1118.abort();\n'+x[0],original)
 assert t.count(original)==1;t=t.replace(original,orig_a,1);changes.append((orig_a,original))
 stats.append({'target':start,'blocks':n,'external_calls':original.count('rt.invoke_chained_'),'return_tails':len(ts),'sites':0})
 # Rewrite linked local calls to this target. The exact delay slot and return
 # address assignment are still executed first. No runtime dispatch accounting
 # is added or skipped; these were originally in-unit transfers.
 call=re.compile(r'(ctx\.gpr\[31\] = \(0x([0-9A-F]{8})u\);\n(?:[^\n]*\n){0,2}?)(\s*goto L_'+start+r';)')
 for m in list(call.finditer(t))[::-1]:
  ret=m[2];assert ret in cases
  old=m[0];new=m[1]+f'''    audit1118.begin({i}u,0x{ret}u);
    if(psp::v1118::mode>=2u){{
        const auto decision={name}(rt,ctx,aot_mem_ref,aot_mem,0x{ret}u,local_transfers,jump_target);
        if(decision==psp::v1118::Expected){{audit1118.leave(jump_target,ctx,aot_mem);local_pc=jump_target;entry_id={cases[ret]}u;goto L_{ret};}}
        audit1118.abort();
        if(decision==psp::v1118::Dispatch){{local_pc=jump_target;entry_id=0u;goto LOCAL_DISPATCH;}}
        return;
    }}
'''+m[3]
  t=t[:m.start()]+new+t[m.end():];changes.append((new,old));stats[-1]['sites']+=1
 assert stats[-1]['sites']>0
t=t.replace(sig,sig+'\n    psp::v1118::Audit audit1118;',1)
inv=t.replace(sig+'\n    psp::v1118::Audit audit1118;',sig,1)
for new,old in reversed(changes):inv=inv.replace(new,old,1)
assert inv==body
out=s[:lo]+''.join(helper)+t+s[hi:];inc='#include "psprecomp/runtime.hpp"';assert out.count(inc)==1
out=out.replace(inc,inc+'\n#include "psp_local_clone_v1118.hpp"',1);q.write_text(out)
print(json.dumps({'targets':stats,'exact_inverse_original':True,'original_source_sha256':hashlib.sha256(s.encode()).hexdigest()}))
