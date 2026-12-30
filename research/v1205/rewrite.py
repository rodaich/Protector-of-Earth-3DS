"""Guard only actual observed original dynamic native-call targets.
Retain live operand load, original guest PC, cached register call wrapper,
direct runtime's safety guards, and original return/unwind decision.
Native entry IDs are cross-checked against the actual compiled sources.
Owner-local emitted target addresses are not distributed.
"""
from pathlib import Path
import argparse,hashlib,json,re
from entry_index import index
PIN='8403261103d886715ec7a4f5397a116b984e8ab46fbf9ecfb1587497750e4ac8'
def one(s,a,b):
 assert s.count(a)==1,(a[:90],s.count(a));return s.replace(a,b,1)
def rewrite(unit,arm,proof,cap=24,min_calls=256):
 s=unit.read_text();assert hashlib.sha256(s.encode()).hexdigest()==PIN
 d=json.loads(proof.read_text());assert d['summary']['original_target_sequence_counts_equal']
 entries,reg,unresolved,files=index(arm);assert not unresolved and entries.keys()==reg
 hot=[]
 for row in d['private_target_counts']:
  t,n=row['target'],row['calls']
  if n<min_calls:break
  if not row['registered'] or t not in entries:continue
  hot.append((t,n,entries[t]['unit'],entries[t]['entry']))
  if len(hot)==cap:break
 assert hot
 start=s.index('L_088499E0:\n');end=s.index('L_088499F8:',start);body=s[start:end]
 anchor='    if (v190_cache.call([&]() { return rt.invoke_chained_call(ctx, &aot_mem_ref); }) && ctx.pc == 0x088499F8u) goto L_088499F8;\n    return;'
 assert body.count(anchor)==1 and body.count('    ctx.pc = jump_target;')==1
 code='''    {
        psp::v1205::before(ctx,v190_cache.value0,v190_cache.value1,jump_target);
        bool result1205=false,used1205=false;
        if(enabled1205){
'''
 def call(t,u,e):
  return f'''            result1205=v190_cache.call([&](){{return rt.v729_known_dynamic<&recomp_unit_{u:04d}_entry,{u}u,{e}u,0x{t:08X}u>(ctx,aot_mem_ref,used1205);}});
'''
 # Frequency-order hottest exact target first; remaining sparse targets
 # use a switch. v729 retains ORIGINAL dynamic generation and dispatch
 # accounting, unlike substituting the ordinary constant-chain helper.
 t,_,u,e=hot[0];code+=f'          if(jump_target==0x{t:08X}u){{\n'+call(t,u,e)+'          }else switch(jump_target){\n'
 for t,n,u,e in hot[1:]:
  code+=f'        case 0x{t:08X}u:\n'+call(t,u,e)+'            break;\n'
 code+='''        default:
            result1205=v190_cache.call([&](){return rt.invoke_chained_call(ctx,&aot_mem_ref);});
            break;
          }
        }else{
            result1205=v190_cache.call([&](){return rt.invoke_chained_call(ctx,&aot_mem_ref);});
        }
        if(used1205)psp::v1205::direct();else psp::v1205::fallback();
        psp::v1205::after(ctx,v190_cache.value0,v190_cache.value1,result1205);
        if(result1205&&ctx.pc==0x088499F8u)goto L_088499F8;
        return;
    }'''
 s=s[:start]+one(body,anchor,code)+s[end:]
 sig='static void v174_merged_entry(Runtime &rt, AllegrexContext &ctx, std::uint16_t direct_entry_id, GuestMemory::AotFastView &aot_mem_ref) {'
 s=one(s,sig,sig+'\n    const bool enabled1205=psp::v1205::enabled();')
 inc='#include "psprecomp/runtime.hpp"';s=one(s,inc,inc+'\n#include "psp_vm_call_direct_v1205.hpp"')
 return s,{'actual_registered_target_count':len(entries),'selected_targets':len(hot),'observed_selected_call_upper':sum(n for _,n,_,_ in hot),'actual_target_census_calls':d['summary']['actual_calls'],'note':'Actual original target census backed guarded source emitter; native call fidelity and performance not yet validated.'}
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('unit',type=Path);p.add_argument('--arm',type=Path,required=True);p.add_argument('--proof',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 s,r=rewrite(a.unit,a.arm,a.proof);a.out.write_text(s);print(json.dumps(r,indent=2))
