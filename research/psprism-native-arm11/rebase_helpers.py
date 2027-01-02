#!/usr/bin/env python3
"""PRISM04: static emitted PC-relative metadata must use module load base,
not physical RAM base. Preserve all address-space memory access code.
Input/output generated original helpers are owner-local only.
"""
import argparse,collections,json,re
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('dest',type=Path);p.add_argument('--module-base',type=lambda x:int(x,0),required=True);p.add_argument('--ram-base',type=lambda x:int(x,0),required=True);a=p.parse_args();assert a.module_base%4==0 and a.ram_base%4==0 and a.module_base!=a.ram_base and a.source.resolve()!=a.dest.resolve();a.dest.mkdir(parents=True,exist_ok=True)
pat=re.compile(r'state\.memory_base\s*\+\s*(0x[0-9a-fA-F]+)U');counts=collections.Counter();file_count=0
for p in sorted(a.source.glob('steps_*.cpp')):
 file_count+=1;lines=[]
 for line in p.read_text().splitlines(keepends=True):
  matches=list(pat.finditer(line))
  for m in matches:
   off=int(m[1],16);assert off%4==0
   stmt=line[:m.start()].split(';')[-1]
   if re.search(r'\bstate\.branch_target\s*=\s*$',stmt):kind='branch_target'
   elif re.search(r'\bstate\.pc\s*=\s*$',stmt):kind='pc'
   elif re.search(r'\bstate\.gpr\[31\]\s*=\s*$',stmt):kind='return_address'
   elif re.search(r'execute_vfpu_static<[^>]+>\(state,\s*$',stmt):kind='vfpu_pc'
   else:raise RuntimeError('unexpected memory-base expression; not rewriting')
   counts[kind]+=1
  newline=pat.sub(lambda m:f'0x{(a.module_base+int(m[1],16))&0xffffffff:08x}U',line)
  assert 'state.memory_base' not in newline
  lines.append(newline)
 (a.dest/p.name).write_text(''.join(lines))
assert file_count>0 and sum(counts.values())>0
print(json.dumps({'helper_units':file_count,'module_base':hex(a.module_base),'ram_base_unchanged':hex(a.ram_base),'corrected_instruction_metadata_references':sum(counts.values()),'counts':dict(counts),'original_body_retained_except_address_metadata':True,'runtime_validated':False},indent=2))
