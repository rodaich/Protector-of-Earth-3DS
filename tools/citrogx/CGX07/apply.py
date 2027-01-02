#!/usr/bin/env python3
"""Source-only opt-in CGX07; requires CGX06 installed and enabled."""
from pathlib import Path
import sys
from rewrite_shader import rewrite
root=Path(sys.argv[1]).resolve();cm=root/'platform/3ds-ben10/CMakeLists.txt';base=root/'runtime/ben10/cgx06/ge.v.pica';dest=root/'runtime/ben10/cgx07/ge.v.pica'
raw=cm.read_bytes();s=raw.decode().replace('\r\n','\n');nl='\r\n' if b'\r\n' in raw else '\n'
a='  option(PSP_CGX06';assert s.count(a)==1;s=s.replace(a,'  option(PSP_CGX07 "Skip exactly zero specular light contribution" OFF)\n'+a,1)
a='  if(PSP_CGX06 AND (NOT PSP_GE_V31';assert s.count(a)==1;s=s.replace(a,'  if(PSP_CGX07 AND NOT PSP_CGX06)\n    message(FATAL_ERROR "CGX07 requires CGX06 and V511")\n  endif()\n'+a,1)
a='    ctr_add_shader_library(psp_v30_shader "${_v30_shader}" OUTPUT';assert s.count(a)==1;s=s.replace(a,'    if(PSP_CGX07)\n      set(_v30_shader "${BEN10_ROOT}/runtime/ben10/cgx07/ge.v.pica")\n    endif()\n'+a,1)
assert not dest.exists();out=rewrite(base.read_bytes());dest.parent.mkdir(parents=True);dest.write_bytes(out);cm.write_bytes(s.replace('\n',nl).encode())
