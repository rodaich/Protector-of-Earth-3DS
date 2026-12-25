#!/usr/bin/env python3
"""Convert only public FFmpeg codec-init mathematical function values into a
portable lookup table. trace_codec_math.c never opens/decodes media. No audio,
compressed packets, PCM samples or user asset-derived bytes are included.
"""
from pathlib import Path
import collections,sys
m=collections.defaultdict(dict)
for line in Path(sys.argv[1]).read_text().splitlines():
 op,x,z,y=line.split();key=int(x,16),int(z,16);v=int(y,16)
 assert op in ('sin','cos','sinf','powf','exp2f')
 assert key not in m[op] or m[op][key]==v
 m[op][key]=v
assert {n:len(v)for n,v in m.items()}=={'sin':2048,'cos':320,'powf':41,'exp2f':64,'sinf':192}
s=['/* Public mathematical coefficients from FFmpeg 7.1.2 codec init only. No media. */','#pragma once','#include <stdint.h>','struct math_entry590{uint64_t x,z,y;};']
for op,rows in sorted(m.items()):
 s.append(f'static const struct math_entry590 math_{op}590[]={{')
 s.extend(f' {{UINT64_C(0x{x:016x}),UINT64_C(0x{z:016x}),UINT64_C(0x{y:016x})}},'for (x,z),y in sorted(rows.items()))
 s.append('};')
Path(sys.argv[2]).write_text('\n'.join(s)+'\n')
