"""Extend exact original opcode66 secondary dispatch with direct original
subtype entries. Actual original relocated secondary table load and budget
remain. Inline only the original closed subtype7 table lookup/store.
"""
from __future__ import annotations
import argparse,importlib.util,re,struct,sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'v1180'))
from plan_clusters import blocks,original_table,BASE
spec=importlib.util.spec_from_file_location('v1182_rewrite',root/'v1182/rewrite.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
def subtype_table(boot):
 original_table(boot)
 data=boot.read_bytes();off=struct.unpack_from('<I',data,28)[0];size,n=struct.unpack_from('<HH',data,42)
 va=((2191<<16)-13680)-BASE
 for i in range(n):
  typ,pos,addr,_,filesz,_,_,_=struct.unpack_from('<8I',data,off+i*size)
  if typ==1 and addr<=va and va+60<=addr+filesz:
   return [f'{BASE+x:08X}' for x in struct.unpack_from('<15I',data,pos+va-addr)]
 raise ValueError('original subtype table missing')
def one(s,a,b):
 assert s.count(a)==1,(a[:90],s.count(a))
 return s.replace(a,b,1)
def rewrite(source,boot):
 b=blocks(source);t=original_table(boot);st=subtype_table(boot)
 s=m.rewrite(source.read_text(),t,b)
 hot={x:st[x-1] for x in (1,5,7,15)}
 assert hot=={1:'08848624',5:'08848640',7:'08848754',15:'088486B8'}
 ids={pc:int(i) for i,pc in re.findall(r'case (\d+)u: goto L_([0-9A-F]{8});',s)}
 label='L_08848608:'
 original=b['08848608']
 anchor='    local_pc = jump_target;'
 assert original.count(anchor)==1
 s=one(s,label+original,label+original.replace(anchor,anchor+'\n    psp::v1183::dispatch(ctx,v190_cache.value0,v190_cache.value1,jump_target);',1))
 target=hot[7];body=b[target];store='aot_mem.aot_store32(ctx.gpr[17] + static_cast<std::uint32_t>(0), v190_cache.value0);'
 assert body.count(store)==1 and body.count('goto L_08848778;')==1
 instrumented=body.replace(store,'psp::v1183::store(aot_mem,ctx.gpr[17] + 0u,v190_cache.value0);',1)
 s=one(s,'L_'+target+':'+body,'L_'+target+':'+instrumented)
 a='''                if(branch1182)goto L_08848778;
                goto L_08848608;'''
 code='''                if(branch1182)goto L_08848778;
                const auto subtype1183=v190_cache.value0;
                v190_cache.value0=(v190_cache.value0-1u)<<2u;
                ctx.gpr[1]=(2191u<<16u)+v190_cache.value0;
                ctx.gpr[1]=aot_mem.aot_load32(ctx.gpr[1]+static_cast<std::uint32_t>(-13680));
                jump_target=ctx.gpr[1];local_pc=jump_target;
                psp::v1183::dispatch(ctx,v190_cache.value0,v190_cache.value1,jump_target);
                if(++local_transfers>=2048u){psp::v1183::mark(&psp::v1183::Stats::budget);ctx.pc=jump_target;return;}
                entry_id=0u;
                switch(subtype1183){
'''
 for k,v in hot.items():
  code+=f'                case {k}u:\n                    if(jump_target==0x{v}u){{entry_id={ids[v]}u;psp::v1183::mark(&psp::v1183::Stats::direct);\n'
  if k==7:
   code+='                    {\n'+instrumented+'                    }\n'
  else:
   code+=f'                    goto L_{v};\n'
  code+='                    }\n                    break;\n'
 code+='''                default:break;
                }
                psp::v1183::mark(&psp::v1183::Stats::fallback);
                goto LOCAL_DISPATCH;'''
 s=one(s,a,code)
 s=one(s,'#include "psp_vm_hot_operand_v1182.hpp"','#include "psp_vm_hot_operand_v1182.hpp"\n#include "psp_vm_subtype_v1183.hpp"')
 return s
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path);p.add_argument('--boot',type=Path,required=True);a=p.parse_args()
 a.output.write_text(rewrite(a.source,a.boot));print('Four original subtype table entries, one original closed subtype body, exact live guard')
