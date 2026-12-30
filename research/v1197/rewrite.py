"""Owner-local bounded original source-block lowering. No game words or
handlers distributed; input is the authenticated original owner-generated AOT.
Each intermediate step fetches its live instruction in original order; if
source identity, next PC, word, table or transfer budget differs, resume the
original decoder/dispatcher without executing a guest operation twice.
"""
from pathlib import Path
import argparse,hashlib,json,re,sys,importlib.util
root=Path(__file__).resolve().parents[1]
def module(name,path):
 spec=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
p=module('pair',root/'v1181/rewrite.py')
sub=module('sub',root/'v1183/rewrite.py')
hm=module('hashmaps',root/'v1195/hash_maps.py')
DECODE=p.DECODE;NEXT=p.NEXT
def mark(s):return f'psp::v1197::mark(&psp::v1197::Stats::{s});'
def wrap(s):return p.STORE.sub(lambda m:'psp::v1197::store<'+str(int(m[1])//8)+'u>(aot_mem,',s)
def dispatch(target,ids,offset):
 return f'''
    ctx.gpr[1]=aot_mem.aot_load32(ctx.gpr[1]+static_cast<std::uint32_t>({offset}));
    jump_target=ctx.gpr[1];local_pc=jump_target;
    if(++local_transfers>=2048u){{{mark('budget_exit')}ctx.pc=jump_target;return;}}
    entry_id=0u;
    if(jump_target!=0x{target}u){{{mark('target_mismatch')}goto LOCAL_DISPATCH;}}
    entry_id={ids[target]}u;
'''
def lower(w,table,b,ids,step,final,native_id):
 op=w>>24;aa=(w>>16)&255;bb=(w>>8)&255;cc=w&255
 literal=f'0x{w:08X}u';target=table[op]
 code=f'''
    if(v190_cache.value0!={literal}){{{mark('word_mismatch')}goto V1197_ORIGINAL_DECODE;}}
    if(!aot_mem.v157_try_store32_main_ram(ctx.gpr[29]+44u,{literal})){{{mark('stack_refused')}goto V1197_ORIGINAL_DECODE;}}
    psp::v1197::decode(ctx,v190_cache.value0,v190_cache.value1);
    ctx.gpr[17]={aa*4}u+ctx.gpr[23];
    ctx.gpr[18]={bb*4}u+ctx.gpr[21];
    v190_cache.value0={cc*4}u+ctx.gpr[22];
    v190_cache.value1+=4u;
    ctx.gpr[6]=1u;
    ctx.gpr[5]={op*4}u;
    ctx.gpr[1]=(2191u<<16u)+ctx.gpr[5];
'''
 code+=dispatch(target,ids,-14704)
 if op==66:
  assert bb>>4==7 and target=='088485EC'
  # Forward the just-written packed stack word only after the original
  # ordinary RAM store succeeded. All secondary dispatch reads remain live.
  code+=f'''
    ctx.gpr[6]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>({literal})));
    v190_cache.value0=7u;
    ctx.gpr[5]=1u;
    ctx.gpr[6]&=4095u;
    v190_cache.value0=(v190_cache.value0-1u)<<2u;
    ctx.gpr[1]=(2191u<<16u)+v190_cache.value0;
'''
  code+=dispatch('08848754',ids,-13680)
  body=b['08848754'];exit_label='L_08848778'
 else:
  body=b[target];assert p.strict(body),(op,target)
  exit_label=NEXT
 dest=NEXT if final else f'V1197_NEXT_{native_id}_{step}'
 assert body.count(f'goto {exit_label};')==1
 code+=mark('steps')+'\n    {\n'+wrap(body).replace(f'goto {exit_label};',f'goto {dest};',1)+'    }\n'
 if not final:
  code+=f'''
{dest}:
    psp::v1197::post(ctx,v190_cache.value0,v190_cache.value1);
    v190_cache.value0=aot_mem.aot_load32(v190_cache.value1);
    if(v190_cache.value1!=base1197+{4*(step+1)}u){{{mark('pc_mismatch')}goto V1197_ORIGINAL_DECODE;}}
'''
 return code
def rewrite(unit,boot,plan,map_proof,header):
 src=unit.read_text();assert hashlib.sha256(src.encode()).hexdigest()==p.PIN
 table=p.original_table(boot);b=p.blocks(unit);ids={pc:int(i)for i,pc in re.findall(r'case (\d+)u: goto L_([0-9A-F]{8});',src)}
 assert sub.subtype_table(boot)[6]=='08848754'
 arrays,_=hm.parse(header.read_text());used={i for arr in arrays for _,i in arr}
 words=json.loads(plan.read_text())['private_native_words'];native=json.loads(map_proof.read_text())['private_native_ids']
 selected={i:[int(w,16)for w in words[k]['original_words_private']]for k,i in native.items()if i in used}
 assert set(selected)==used and all(2<=len(w)<=10 for w in selected.values())
 for k,i in native.items():
  if i in used:
   assert hashlib.sha256(b''.join(w.to_bytes(4,'little')for w in selected[i])).hexdigest()==k
 handlers={('08848754' if w>>24==66 else table[w>>24])for ws in selected.values()for w in ws}
 for t in handlers:src=p.one(src,'L_'+t+':'+b[t],'L_'+t+':'+wrap(b[t]))
 # The baseline post point occurs immediately before original fetch.
 src=p.one(src,'L_08847920:\n','L_08847920:\n    psp::v1197::post(ctx,v190_cache.value0,v190_cache.value1);\n')
 cases=['L_088478C0:','    if(psp::v1197::enabled()){','      const auto bound1197=psp::v1197::lookup(v190_cache.value1);','      if(bound1197.valid)switch(bound1197.id){']
 for i,ws in sorted(selected.items()):
  cases.extend([f'      case {i}u: {{','        const auto base1197=v190_cache.value1;',mark('entries')])
  for j,w in enumerate(ws):cases.append(lower(w,table,b,ids,j,j+1==len(ws),i))
  cases.append('      }')
 cases+=['      default:break;','      }','    }','V1197_ORIGINAL_DECODE:','    psp::v1197::decode(ctx,v190_cache.value0,v190_cache.value1);','    {','      const auto word157=v190_cache.value0;']
 src=p.one(src,DECODE,'\n'.join(cases))
 src=p.one(src,p.INC,p.INC+'\n#include "psp_source_block_runtime_v1197.hpp"')
 return src,dict(native_blocks=len(selected),native_words=sum(map(len,selected.values())),source_offsets=sum(map(len,arrays)),original_handlers=len(handlers),generated_bytes=len(src))
def main():
 p=argparse.ArgumentParser();p.add_argument('unit',type=Path);p.add_argument('--boot',type=Path,required=True);p.add_argument('--plan',type=Path,required=True);p.add_argument('--map-proof',type=Path,required=True);p.add_argument('--map-header',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args()
 out,report=rewrite(a.unit,a.boot,a.plan,a.map_proof,a.map_header)
 a.out.write_text(out);print(json.dumps(report,indent=2))
if __name__=='__main__':main()
