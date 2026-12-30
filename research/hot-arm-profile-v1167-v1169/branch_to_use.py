#!/usr/bin/env python3
"""Diagnostic-only conversion from exact branch feedback graph to full PGO.
Only the same four measured compile commands change. No generated input,
runtime macro, link library or original asset is touched."""
from pathlib import Path
import re,sys
a,b=map(Path,sys.argv[1:]);s=a.read_text()
names={f'generated_unit_{i:04}.o' for i in (16,24,49,54)}
out=[];current=None;seen=set()
for line in s.splitlines(keepends=True):
 if line.startswith('build '):
  m=re.match(r'build [^\n:]*?/(generated_unit_[0-9]+\.o):',line)
  current=m[1] if m else None
 if current in names and line.startswith('  FLAGS = '):
  assert current not in seen
  assert line.count('-fbranch-probabilities')==line.count('-fprofile-dir=v1167-pgo')==1,current
  assert '-Werror=coverage-mismatch' in line and '-fno-fast-math' in line and '-ffp-contract=off' in line
  line=line.replace('-fbranch-probabilities','-fprofile-use=v1167-pgo -fprofile-partial-training').replace(' -fprofile-dir=v1167-pgo','')
  seen.add(current)
 out.append(line)
assert seen==names,(seen,names)
b.write_text(''.join(out))
print('Full PGO only these four exact units:',','.join(sorted(seen)))
