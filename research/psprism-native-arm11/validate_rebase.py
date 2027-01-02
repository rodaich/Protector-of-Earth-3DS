#!/usr/bin/env python3
"""Independently validate rewritten PC metadata from original decoded words.
Output numeric-only proof; no original words or source in receipt.
"""
import argparse,collections,json,re,struct
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('old',type=Path);p.add_argument('new',type=Path);p.add_argument('words',type=Path);p.add_argument('--module-base',type=lambda x:int(x,0),required=True);a=p.parse_args()
wordmap=dict(struct.iter_unpack('<II',a.words.read_bytes()));stats=collections.Counter();bad=collections.Counter();pat=re.compile(r'state\.memory_base\s*\+\s*(0x[0-9a-fA-F]+)U')
for f in sorted(a.old.glob('steps_*.cpp')):
 old=f.read_text().splitlines();new=(a.new/f.name).read_text().splitlines();assert len(old)==len(new)
 for line,patched in zip(old,new):
  refs=list(pat.finditer(line));assert pat.sub(lambda m:f'0x{(a.module_base+int(m[1],16))&0xffffffff:08x}U',line)==patched
  if not refs:continue
  pc=int(re.match(r'case (\d+)U:',line)[1]);w=wordmap[pc];op=w>>26;delta=struct.unpack('<h',struct.pack('<H',w&65535))[0];branch=(pc+4+4*delta)&0xffffffff
  jump=((pc+4)&0xf0000000)|((w&0x3ffffff)<<2)
  for m in refs:
   v=(a.module_base+int(m[1],16))&0xffffffff;stmt=line[:m.start()].split(';')[-1]
   if re.search(r'\bstate\.branch_target\s*=\s*$',stmt):kind='branch_target';exp=jump if op in (2,3)else branch
   elif re.search(r'\bstate\.pc\s*=\s*$',stmt):kind='pc';exp=(pc+8)&0xffffffff
   elif re.search(r'\bstate\.gpr\[31\]\s*=\s*$',stmt):kind='return_address';exp=(pc+8)&0xffffffff
   elif re.search(r'execute_vfpu_static<[^>]+>\(state,\s*$',stmt):kind='vfpu_pc';exp=pc
   else:raise ValueError('unexpected metadata context')
   # Some emitter branches (likely with static target equal skip) are both exact targets.
   stats[kind]+=1
   if exp!=v:bad[kind]+=1
print(json.dumps({'independent_original_decoder_metadata_checks':sum(stats.values()),'counts':dict(stats),'mismatches':dict(bad),'exact':not bad,'actual_gameplay_validated':False},indent=2));assert not bad,bad
