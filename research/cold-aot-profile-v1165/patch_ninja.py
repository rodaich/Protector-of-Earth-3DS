#!/usr/bin/env python3
"""Diagnostic compiler-only experiment: no CMake reconfiguration/codegen.
An actual maintained CMake option is in patch_cmake.py if this wins.
"""
from pathlib import Path
import argparse,re,json,hashlib
p=argparse.ArgumentParser();p.add_argument('ninja',type=Path);p.add_argument('profile',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
hot=set(re.findall(r'generated_unit_[0-9]+\.cpp',a.profile.read_text()))
assert len(hot)>=10
# Measured V673 selected units include 24. Preserve 0/50 conservatively.
hot|={f'generated_unit_{x:04}.cpp' for x in (0,16,17,24,31,49,50,54)}
src=a.ninja.read_text()
out=[];seen=set();cold=[];kept=[];unit=None
for l in src.splitlines(keepends=True):
 if l.startswith('build '):
  q=re.match(r'build [^\n:]*?/((?:generated_unit_[0-9]+))\.o:',l)
  unit=q[1]+'.cpp' if q else None
 if unit and l.startswith('  FLAGS = '):
  assert unit not in seen,unit
  seen.add(unit)
  assert '-fno-fast-math' in l and '-ffp-contract=off' in l and '-fno-lto' in l,unit
  if unit in hot or re.search(r'(?<!\S)-fschedule-insns(?:2)?(?!\S)',l):
   kept.append(unit)
  else:
   assert '-O3' in l
   l=l.rstrip('\n')+' -Os -fno-gcse -fno-schedule-insns -fno-schedule-insns2 -fno-fast-math -ffp-contract=off -fno-lto\n'
   cold.append(unit)
  unit=None
 out.append(l)
assert len(seen)>=50 and len(cold)>=20 and len(kept)>=len(hot), (len(seen),len(cold),len(kept))
assert hot<=seen
r=''.join(out);a.output.write_text(r)
print(json.dumps({'input_sha':hashlib.sha256(src.encode()).hexdigest(),'output_sha':hashlib.sha256(r.encode()).hexdigest(),'cold':cold,'unchanged_hot':kept,'actual_units':len(seen)},indent=2))
