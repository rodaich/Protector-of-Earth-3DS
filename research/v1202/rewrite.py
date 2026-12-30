"""Owner-local native closed-CFG source-block lowering, including multiword
instructions and live operand reads. This code generator relies on exact
actual successor proof and FileInfo record validation; generated original
machine/handler code stays on the owner's build environment.
"""
from pathlib import Path
import argparse,hashlib,importlib.util,json,re,struct,sys
root=Path(__file__).resolve().parents[1]
def module(name,path):
 s=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
base=module('v1197',root/'v1197/rewrite.py')
cfg=module('v1199',root/'v1199/closed_cfg.py')
p=base.p
def mark(x):return base.mark(x).replace('v1197','v1202')
def wrap(s):return base.wrap(s).replace('v1197','v1202')
def dispatch(*args):return base.dispatch(*args).replace('v1197','v1202')
def clone(desc,g,b,prefix,dest):
 nodes=desc['nodes'];node_set=set(nodes);parts=[]
 def target(t):
  if t==desc['exit']:return dest
  if t in node_set:return f'{prefix}_{t}'
  # Only unreachable literal branch arms may refer outside the clone.
  return f'L_{t}'
 for t in nodes:
  body=b[t];edges=p.re.findall(r'goto L_([0-9A-F]{8});',body)
  assert set(g[t][1])<=node_set|{desc['exit']}
  for unused in set(edges)-node_set-{desc['exit']}:
   assert unused not in g[t][1] and cfg.inv.CONST_BRANCH.search(body), (t,unused)
  body=re.sub(r'goto L_([0-9A-F]{8});',lambda m:f'goto {target(m[1])};',wrap(body))
  if not edges:
   assert len(g[t][1])==1
   body+=f'\n    goto {target(g[t][1][0])};\n'
  parts.append(f'{prefix}_{t}:\n    {{\n{body}    }}\n')
 return f'    goto {prefix}_{desc["entry"]};\n'+''.join(parts)
def descriptor(word,pri,sec):
 op=word>>24
 v,why=sec.get((word>>12)&15,(None,None))if op==66 else pri[op]
 if not v:raise ValueError(f'non-closed handler: {why}')
 return v
def step_code(st,table,subtable,ids,pri,sec,g,b,index,block,final,next_off):
 w=int(st['word'],16);width=st['width'];d=descriptor(w,pri,sec);assert d['words']==width
 op=w>>24;aa=(w>>16)&255;bb=(w>>8)&255;cc=w&255;lit=f'0x{w:08X}u'
 code=f'''
    if(v190_cache.value0!={lit}){{{mark('word_mismatch')}goto V1202_ORIGINAL_DECODE;}}
    if(!aot_mem.v157_try_store32_main_ram(ctx.gpr[29]+44u,{lit})){{{mark('stack_refused')}goto V1202_ORIGINAL_DECODE;}}
    psp::v1202::decode(ctx,v190_cache.value0,v190_cache.value1);
    ctx.gpr[17]={aa*4}u+ctx.gpr[23];
    ctx.gpr[18]={bb*4}u+ctx.gpr[21];
    v190_cache.value0={cc*4}u+ctx.gpr[22];
    v190_cache.value1+=4u;
    ctx.gpr[6]=1u;
    ctx.gpr[5]={op*4}u;
    ctx.gpr[1]=(2191u<<16u)+ctx.gpr[5];
'''
 code+=dispatch(table[op],ids,-14704)
 if op==66:
  subtype=bb>>4
  assert 1<=subtype<=15 and table[op]=='088485EC' and subtable[subtype-1]==d['entry']
  code+=f'''
    ctx.gpr[6]=static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>({lit})));
    v190_cache.value0={subtype}u;
    ctx.gpr[5]=1u;
    ctx.gpr[6]&=4095u;
    v190_cache.value0=(v190_cache.value0-1u)<<2u;
    ctx.gpr[1]=(2191u<<16u)+v190_cache.value0;
'''
  code+=dispatch(d['entry'],ids,-13680)
 else:assert table[op]==d['entry']
 dest=p.NEXT if final else f'V1202_NEXT_{block}_{index}'
 code+=mark('steps')+'\n'+clone(d,g,b,f'V1202_CFG_{block}_{index}',dest)
 if not final:
  assert next_off==st['offset']+4*width
  code+=f'''
{dest}:
    psp::v1202::post(ctx,v190_cache.value0,v190_cache.value1);
    v190_cache.value0=aot_mem.aot_load32(v190_cache.value1);
    if(v190_cache.value1!=base1202+{next_off}u){{{mark('pc_mismatch')}goto V1202_ORIGINAL_DECODE;}}
'''
 return code
def rewrite(unit,boot,plan,map_proof,header):
 s=unit.read_text();assert hashlib.sha256(s.encode()).hexdigest()==p.PIN
 ids={pc:int(i)for i,pc in re.findall(r'case (\d+)u: goto L_([0-9A-F]{8});',s)}
 table=p.original_table(boot);subtable=cfg.inv.subtype_table(boot);pri,sec,g,b=cfg.inventory(unit,boot)
 arrays,_=base.hm.parse(header.read_text());used={i for arr in arrays for _,i in arr}
 native=json.loads(plan.read_text())['private_blocks'];mapped=json.loads(map_proof.read_text())['private_native_ids']
 selected={i:native[k]['steps_private']for k,i in mapped.items()if i in used}
 assert set(selected)==used
 for k,i in mapped.items():
  if i in used:
   steps=selected[i];raw=b''.join(struct.pack('<III',st['offset'],int(st['word'],16),st['width'])for st in steps)
   assert hashlib.sha256(raw).hexdigest()==k
   assert steps[0]['offset']==0 and len(steps)>=2
 handlers={node for steps in selected.values()for st in steps for node in descriptor(int(st['word'],16),pri,sec)['nodes']}
 for t in handlers:s=p.one(s,'L_'+t+':'+b[t],'L_'+t+':'+wrap(b[t]))
 s=p.one(s,'L_08847920:\n','L_08847920:\n    psp::v1202::post(ctx,v190_cache.value0,v190_cache.value1);\n')
 cases=['L_088478C0:','    if(psp::v1202::enabled()){','      const auto binding1202=psp::v1202::lookup(v190_cache.value1);','      if(binding1202.valid)switch(binding1202.id){']
 for block,steps in sorted(selected.items()):
  cases += [f'      case {block}u: {{','        const auto base1202=v190_cache.value1;',mark('entries')]
  for i,st in enumerate(steps):cases.append(step_code(st,table,subtable,ids,pri,sec,g,b,i,block,i+1==len(steps),steps[i+1]['offset']if i+1<len(steps)else 0))
  cases.append('      }')
 cases+=['      default:break;','      }','    }','V1202_ORIGINAL_DECODE:','    psp::v1202::decode(ctx,v190_cache.value0,v190_cache.value1);','    {','      const auto word157=v190_cache.value0;']
 s=p.one(s,p.DECODE,'\n'.join(cases));s=p.one(s,p.INC,p.INC+'\n#include "psp_source_block_runtime_v1202.hpp"')
 return s,dict(native_blocks=len(selected),native_instructions=sum(map(len,selected.values())),native_multiword_instructions=sum(st['width']>1 for steps in selected.values()for st in steps),original_closed_cfg_nodes=len(handlers),source_offsets=sum(map(len,arrays)),generated_bytes=len(s))
if __name__=='__main__':
 p0=argparse.ArgumentParser();p0.add_argument('unit',type=Path);p0.add_argument('--boot',type=Path,required=True);p0.add_argument('--plan',type=Path,required=True);p0.add_argument('--map-proof',type=Path,required=True);p0.add_argument('--map-header',type=Path,required=True);p0.add_argument('--out',type=Path,required=True);a=p0.parse_args()
 out,report=rewrite(a.unit,a.boot,a.plan,a.map_proof,a.map_header);a.out.write_text(out);print(json.dumps(report,indent=2))
