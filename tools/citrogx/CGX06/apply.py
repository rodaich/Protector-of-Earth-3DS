#!/usr/bin/env python3
"""Opt-in CGX06 shader-only native PICA optimization. Unchanged CPU code."""
from pathlib import Path
import sys
from rewrite_shader import rewrite
root=Path(sys.argv[1]).resolve()
cm=root/"platform/3ds-ben10/CMakeLists.txt"
v511=root/"runtime/ben10/v511/ge.v.pica"
dest=root/"runtime/ben10/cgx06/ge.v.pica"
raw=cm.read_bytes();s=raw.decode().replace("\r\n","\n");nl="\r\n" if b"\r\n" in raw else "\n"
def one(old,new):
    global s
    if s.count(old)!=1:raise SystemExit("CGX06 incompatible CMake anchor: "+old[:80])
    s=s.replace(old,new,1)
one("  option(PSP_GE_V31","  option(PSP_CGX06 \"Defer lighting-only PICA vertex computations\" OFF)\n  option(PSP_GE_V31")
one("  if(PSP_GE_V32 AND (NOT PSP_GE_V31 OR NOT PSP_GE_V30))","""  if(PSP_CGX06 AND (NOT PSP_GE_V31 OR NOT PSP_GE_V30 OR NOT PSP_V502_AUDITED_FORMATS OR PSP_V384_TEXTURE_PALETTE))
    message(FATAL_ERROR "CGX06 requires native V511 raw vertex shader and no palette experiment")
  endif()
  if(PSP_GE_V32 AND (NOT PSP_GE_V31 OR NOT PSP_GE_V30))""")
one('    ctr_add_shader_library(psp_v30_shader "${_v30_shader}" OUTPUT', '''    if(PSP_CGX06)
      set(_v30_shader "${BEN10_ROOT}/runtime/ben10/cgx06/ge.v.pica")
    endif()
    ctr_add_shader_library(psp_v30_shader "${_v30_shader}" OUTPUT''')
if dest.exists():raise SystemExit("CGX06 already installed")
out=rewrite(v511.read_bytes());dest.parent.mkdir(parents=True);dest.write_bytes(out)
cm.write_bytes(s.replace("\n",nl).encode())
print("CGX06 installed: shader-only, CMake OFF by default")
