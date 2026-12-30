"""Shared native suffix compiler with terminal original-handler handoff.
Closed intermediate nodes use the exact validated V1202/V1216 handler
graph; a width-zero terminal only lowers the already-fetched original
instruction's operands and live dispatch, then jumps to its unchanged
original AOT handler. No unknown width/branch/call is simulated.
"""
from pathlib import Path
import argparse,hashlib,importlib.util,json,re,struct
root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('v1202',root/'v1202/rewrite.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
p=m.p
def terminal(w,table,ids):
 op=w>>24;aa=(w>>16)&255;bb=(w>>8)&255;cc=w&255;lit=f'0x{w:08X}u'
 code=f'''
    if(v190_cache.value0!={lit}){{psp::v1218::mark(&psp::v1218::Stats::word_mismatch);goto V1218_ORIGINAL_DECODE;}}
    if(!aot_mem.v157_try_store32_main_ram(ctx.gpr[29]+44u,{lit})){{psp::v1218::mark(&psp::v1218::Stats::stack_refused);goto V1218_ORIGINAL_DECODE;}}
    psp::v1218::decode(ctx,v190_cache.value0,v190_cache.value1);
    ctx.gpr[17]={aa*4}u+ctx.gpr[23];ctx.gpr[18]={bb*4}u+ctx.gpr[21];
    v190_cache.value0={cc*4}u+ctx.gpr[22];v190_cache.value1+=4u;
    ctx.gpr[6]=1u;ctx.gpr[5]={op*4}u;ctx.gpr[1]=(2191u<<16u)+ctx.gpr[5];
'''
 code+=m.dispatch(table[op],ids,-14704).replace('v1197','v1218').replace('v1202','v1218')
 code+='    psp::v1218::mark(&psp::v1218::Stats::steps);psp::v1218::mark(&psp::v1218::Stats::terminal);\n'
 code+=f'    goto L_{table[op]};\n'
 return code
def rewrite(unit,boot,plan,map_proof,header):
 s=unit.read_text();assert hashlib.sha256(s.encode()).hexdigest()==p.PIN
 ids={pc:int(i)for i,pc in re.findall(r'case (\d+)u: goto L_([0-9A-F]{8});',s)}
 table=p.original_table(boot);subtable=m.cfg.inv.subtype_table(boot);pri,sec,g,b=m.cfg.inventory(unit,boot)
 arrays,_=m.base.hm.parse(header.read_text());used={i for arr in arrays for _,i in arr}
 native=json.loads(plan.read_text())['private_blocks'];mapped=json.loads(map_proof.read_text())['private_native_ids']
 selected={};handlers=set()
 for key,i in mapped.items():
  if i not in used:continue
  steps=native[key]['steps_private'];raw=b''.join(struct.pack('<III',st['offset'],int(st['word'],16),st['width'])for st in steps)
  assert hashlib.sha256(raw).hexdigest()==key and len(steps)>=2 and steps[0]['offset']==0
  assert all(a['width']>0 and a['offset']+4*a['width']==b['offset']for a,b in zip(steps,steps[1:]))
  seq=tuple((int(st['word'],16),st['width'])for st in steps)
  assert all(m.descriptor(w,pri,sec)['words']==width for w,width in seq if width)
  assert all(width>0 for w,width in seq[:-1])
  selected[i]=seq
  handlers.update(node for w,width in seq if width for node in m.descriptor(w,pri,sec)['nodes'])
 assert set(selected)==used
 suffixes={seq[i:]for seq in selected.values()for i in range(len(seq))}
 ordered=sorted(suffixes,key=lambda x:(len(x),x));nodeid={node:i+1 for i,node in enumerate(ordered)}
 def rename(s):return s.replace('v1197','v1218').replace('v1202','v1218').replace('V1202','V1218').replace('base1202','base1218')
 for t in handlers:s=p.one(s,'L_'+t+':'+b[t],'L_'+t+':'+rename(m.wrap(b[t])))
 s=p.one(s,'L_08847920:\n','L_08847920:\n    psp::v1218::post(ctx,v190_cache.value0,v190_cache.value1);\n')
 c=['L_088478C0:','    if(psp::v1218::enabled()){','      const auto binding1218=psp::v1218::lookup(v190_cache.value1);','      if(binding1218.valid)switch(binding1218.id){']
 for i,seq in sorted(selected.items()):c.append(f'      case {i}u: psp::v1218::mark(&psp::v1218::Stats::entries); goto V1218_NODE_{nodeid[seq]};')
 c+=['      default:break;','      }','    }','    goto V1218_ORIGINAL_DECODE;']
 for node in ordered:
  i=nodeid[node];(w,width)=node[0];last=len(node)==1
  c.extend([f'V1218_NODE_{i}:','    {','      const auto base1218=v190_cache.value1;'])
  if not width:
   assert last;c.append(terminal(w,table,ids))
  else:
   st={'word':f'{w:08x}','width':width,'offset':0};c.append(rename(m.step_code(st,table,subtable,ids,pri,sec,g,b,0,i,last,0 if last else 4*width)))
  if not last:c.append(f'      goto V1218_NODE_{nodeid[node[1:]]};')
  c.append('    }')
 c+=['V1218_ORIGINAL_DECODE:','    psp::v1218::decode(ctx,v190_cache.value0,v190_cache.value1);','    {','      const auto word157=v190_cache.value0;']
 s=p.one(s,p.DECODE,'\n'.join(c));s=p.one(s,p.INC,p.INC+'\n#include "psp_source_block_runtime_v1218.hpp"')
 N=sum(map(len,selected.values()))
 return s,dict(native_blocks=len(selected),native_instruction_occurrences=N,native_terminal_occurrences=sum(not width for seq in selected.values()for _,width in seq),shared_native_nodes=len(ordered),shared_terminal_nodes=sum(not node[0][1]for node in ordered),source_offsets=sum(map(len,arrays)),generated_bytes=len(s))
if __name__=='__main__':
 a=argparse.ArgumentParser();a.add_argument('unit',type=Path);a.add_argument('--boot',type=Path,required=True);a.add_argument('--plan',type=Path,required=True);a.add_argument('--map-proof',type=Path,required=True);a.add_argument('--map-header',type=Path,required=True);a.add_argument('--out',type=Path,required=True);x=a.parse_args()
 s,r=rewrite(x.unit,x.boot,x.plan,x.map_proof,x.map_header);x.out.write_text(s);print(json.dumps(r,indent=2))
