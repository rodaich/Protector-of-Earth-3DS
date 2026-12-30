#!/usr/bin/env python3
"""Diagnostic selective inter-unit LTO for current measured hot AOT, not game-specific source.
Guard exact unit set and strict float options, leave all other compile inputs unchanged."""
from pathlib import Path
import re,sys,json
a,b=map(Path,sys.argv[1:]);s=a.read_text()
units=(16,24,30,31,49,54)
names={f'generated_unit_{i:04}.o' for i in units};out=[];current=None;seen=set();link=False;link_checked=False
for line in s.splitlines(keepends=True):
 if line.startswith('build '):
  link=line.startswith('build psp_iso_launcher.elf:');q=re.match(r'build [^\n:]*?/(generated_unit_[0-9]+\.o):',line);current=q[1] if q else None
 if current in names and line.startswith('  FLAGS = '):
  assert current not in seen
  assert '-fno-lto' in line and '-fno-fast-math' in line and '-ffp-contract=off' in line,current
  # No profiling mode in this separate comparison.
  assert '-fprofile-use' not in line and '-fbranch-probabilities' not in line and '-fprofile-generate' not in line,current
  line=line.rstrip('\n')+' -flto=1 -fipa-cp-clone -fno-fast-math -ffp-contract=off\n'
  seen.add(current)
 if link and line.startswith('  LINK_FLAGS = '):
  assert '-flto' in line and '-fno-lto' not in line
  line=line.rstrip('\n')+' -Werror=lto-type-mismatch\n';link_checked=True
 out.append(line)
assert seen==names and link_checked,(seen,names,link_checked)
b.write_text(''.join(out))
print(json.dumps({'selective_lto_units':sorted(seen),'count':len(seen),'strict_fp_preserved':True,'profile_feedback_disabled':True}))
