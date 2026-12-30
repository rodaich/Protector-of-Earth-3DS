#!/usr/bin/env python3
"""A missing measured generated function or count file is fatal.
GCC may omit inline header helpers during instrumentation even though the
feedback compilation materializes them. Keep compiler fallback only for
these header functions; retain fatal coverage/checksum mismatch."""
from pathlib import Path
import re,sys,json
s=Path(sys.argv[1]).read_text(errors='replace')
rows=[]
for l in s.splitlines():
 if '[-Wmissing-profile]' not in l and '[-Werror=missing-profile]' not in l:continue
 m=re.match(r'^(.+?):\d+:\d+: warning: profile for function .+ not found in profile data \[-Wmissing-profile\]$',l)
 assert m and Path(m[1]).suffix in ('.hpp','.h'),f'Missing actual profile/count, stop: {l}'
 rows.append(Path(m[1]).name)
assert '[-Wcoverage-mismatch]' not in s and '[-Werror=coverage-mismatch]' not in s
print(json.dumps({'header_only_missing_helpers':len(rows),'header_files':sorted(set(rows)),'no_missing_generated_function_or_count_file':True,'no_coverage_mismatch':True}))
