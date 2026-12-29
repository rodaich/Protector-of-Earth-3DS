"""Build-time supplemental AOT linker. Append newly proven entry blocks without
renumbering old dense IDs or changing old optimized bodies. Owner local only.
Full reference codegen must be same generator/flags except closed-gap seed pass.
"""
import argparse,pathlib,re,json,collections
CALL=re.compile(r'(invoke_chained_direct_ref<&recomp_unit_(\d{4})_entry, (\d+)u, )(\d+)u, (0x([0-9A-Fa-f]{8})u>)')
def parse(p):
 s=p.read_text();u=int(p.stem[-4:]);mark=f'\nvoid recomp_unit_{u:04d}('
 end=s.index(mark);pre=s[:end]
 ms=list(re.finditer(r'(?m)^L_([0-9A-F]{8}):\n',pre))
 blocks={int(m[1],16):pre[m.end():ms[i+1].start()] if i+1<len(ms)else pre[m.end():].removesuffix('}\n') for i,m in enumerate(ms)}
 ids={int(pc,16):int(i) for i,pc in re.findall(r'case (\d+)u: goto L_([0-9A-F]{8});',pre)}
 base=re.search(r'const std::uint32_t entry_delta = local_pc - 0x([0-9A-F]+)u;',pre)
 span=re.search(r'entry_id = \(entry_delta < (\d+)u && \(entry_delta & 3u\) == 0u\)',pre)
 table=re.search(r'(static const std::uint16_t kEntryIds_recomp_unit_'+f'{u:04d}'+r'\[(\d+)\] = \{)([^}]+)(\};)',pre)
 assert base and span and table and set(blocks)==set(ids),(p.name,'original shape')
 vals=[int(x)for x in re.findall(r'\d+',table[3])]
 base,span=int(base[1],16),int(span[1])
 assert len(vals)==int(table[2]) and len(vals)*4==span
 assert all(base<=pc<base+span and vals[(pc-base)//4]==i for pc,i in ids.items())
 return dict(path=p,s=s,u=u,base=base,span=span,ids=ids,blocks=blocks,table=table,values=vals)
def map_units(fs):
 return {int(f.stem[-4:]):parse(f) for f in fs if re.fullmatch(r'generated_unit_\d{4}\.cpp',f.name)}
def normalize(t,ids):
 def sub(m):
  u=int(m[2]);assert u==int(m[3]);pc=int(m[6],16)
  eid=ids.get((u,pc));assert eid is not None,(u,hex(pc))
  return m[1]+str(eid)+'u, '+m[5]
 return CALL.sub(sub,t)
def run(old,full,final,out,report):
 o=map_units(old.glob('generated_unit_*.cpp'));n=map_units(full.glob('generated_unit_*.cpp'))
 assert set(o)==set(n) and o
 ids={};extra={}
 for u in o:
  a,b=o[u],n[u];assert (a['base'],a['span'])==(b['base'],b['span']) and a['ids'].keys()<=b['ids'].keys()
  oldids=a['ids'];new=sorted(b['ids'].keys()-oldids.keys());extra[u]=new
  for pc,i in oldids.items():ids[u,pc]=i
  k=max(oldids.values())
  for pc in new:k+=1;assert k<65536;ids[u,pc]=k
 # Every old generated block must remain exactly identical after reconciling
 # entry IDs. Do not infer semantic equivalence from changed instructions.
 for u in o:
  for pc,body in o[u]['blocks'].items():
   assert normalize(n[u]['blocks'][pc],ids)==body,(u,hex(pc),'old original block changed')
 final=list(final);paths=[];proof=[];out.mkdir(parents=True,exist_ok=True)
 for f in final:
  m=re.fullmatch(r'generated_unit_(\d{4})\.cpp',f.name)
  if not m or not extra.get(int(m[1])):paths.append(f.resolve().as_posix());continue
  u=int(m[1]);a=parse(f);old=o[u]
  assert a['ids']==old['ids'] and a['values']==old['values'] and (a['base'],a['span'])==(old['base'],old['span'])
  s=a['s'];t=s;edits=[];values=list(a['values'])
  for pc in extra[u]:
   i=(pc-a['base'])//4;assert values[i]==0;values[i]=ids[u,pc]
  oldtable=a['table'][0]
  newtable=a['table'][1]+'\n'+''.join('    '+', '.join(map(str,values[i:i+32]))+',\n' for i in range(0,len(values),32))+a['table'][4]
  assert t.count(oldtable)==1;t=t.replace(oldtable,newtable,1);edits.append((newtable,oldtable))
  x='    default:\n        if (local_transfers == 0u) rt.unregistered_entry(ctx.pc);'
  y=''.join(f'    case {ids[u,pc]}u: goto L_{pc:08X};\n' for pc in extra[u])+x
  assert t.count(x)==1;t=t.replace(x,y,1);edits.append((y,x))
  x=f'\n}}\n\nvoid recomp_unit_{u:04d}('
  added=''.join(f'L_{pc:08X}:\n'+normalize(n[u]['blocks'][pc],ids) for pc in extra[u])
  y='\n'+added+'}\n\n'+f'void recomp_unit_{u:04d}('
  assert t.count(x)==1;t=t.replace(x,y,1);edits.append((y,x))
  x='\n}\n} // namespace psprecomp'
  # Existing unit registration retained, new PCs use the exact same original
  # unit function pointer, so the original generated unit is not poisoned.
  registrations=''.join(f'    runtime.register_function(0x{pc:08X}u, &recomp_unit_{u:04d}, "recomp_unit_{u:04d}");\n' for pc in extra[u])
  y='\n'+registrations+'}\n} // namespace psprecomp'
  assert t.count(x)==1;t=t.replace(x,y,1);edits.append((y,x))
  inv=t
  for new,orig in reversed(edits):inv=inv.replace(new,orig,1)
  assert inv==s
  d=out/f.name
  if not d.exists() or d.read_text()!=t:d.write_text(t)
  a2=parse(d);assert all(a2['ids'][pc]==i for pc,i in old['ids'].items());assert set(a2['ids'])==set(n[u]['ids'])
  paths.append(d.resolve().as_posix());proof.append({'unit':u,'new_entries':len(extra[u]),'existing_ids_preserved':len(old['ids']),'old_bodies_preserved':True})
 result={'paths':paths,'units':proof,'total_new_entries':sum(x['new_entries']for x in proof),'old_reference_all_blocks_exact':True}
 report.write_text(json.dumps({k:v for k,v in result.items()if k!='paths'},indent=2)+'\n');return result
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--old',type=pathlib.Path,required=True);p.add_argument('--full',type=pathlib.Path,required=True);p.add_argument('--out',type=pathlib.Path,required=True);p.add_argument('--report',type=pathlib.Path,required=True);p.add_argument('sources',type=pathlib.Path,nargs='+');a=p.parse_args();print(json.dumps(run(a.old,a.full,a.sources,a.out,a.report)))
