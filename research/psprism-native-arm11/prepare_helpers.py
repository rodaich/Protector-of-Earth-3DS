#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Adapted from psprism (Copyright (C) 2026 Anthony Hofmeister), commit 5bee4129098966a44c2122e820d2d7752cb0dcc2.
# Upstream: https://github.com/anthonyhfm/psprism ; interface and implementation changed for this research.
"""Create isolated local psprism helper namespace + existing memory callbacks.
All GPL source notice preserved; generated game source remains private.
"""
import argparse,hashlib,re
from pathlib import Path
def anchor(s,a,b):
 assert s.count(a)==1,a
 return s.replace(a,b,1)
def prepare(up,out,steps):
 inc=out/'include/prism_backend';inc.mkdir(parents=True,exist_ok=True)
 for f in (up/'include/psprecomp').glob('*.hpp'):
  s=f.read_text().replace('namespace psprecomp','namespace prism_backend').replace('psprecomp::','prism_backend::').replace('<psprecomp/','<prism_backend/')
  if f.name=='runtime.hpp':
   # Appended fields leave the native assembly State ABI untouched.
   a='    std::uint8_t* reservation{};'
   s=anchor(s,a,a+'''
    void* bridge_opaque{};
    std::uint32_t(*bridge_read)(void*,unsigned,std::uint32_t,std::uint32_t){};
    void(*bridge_write)(void*,unsigned,std::uint32_t,std::uint32_t){};
''')
   for w,t in [(1,'uint8_t'),(2,'uint16_t'),(4,'uint32_t')]:
    a=f'inline std::{t} load{8*w}(State& state, std::uint32_t address) {{'
    s=anchor(s,a,a+f'\n    if(state.bridge_read)return static_cast<std::{t}>(state.bridge_read(state.bridge_opaque,{w}u,address,0u));\n')
    a=f'inline void store{8*w}(State& state, std::uint32_t address, std::{t} value) {{'
    s=anchor(s,a,a+f'\n    if(state.bridge_write){{state.bridge_write(state.bridge_opaque,{w}u,address,value);return;}}\n')
   for kind,n in [('left',5),('right',6)]:
    a=re.search(r'inline std::uint32_t load_word_'+kind+r'\(State& state, std::uint32_t address,\s*std::uint32_t value\) \{',s)
    assert a;s=anchor(s,a[0],a[0]+f'\n    if(state.bridge_read)return state.bridge_read(state.bridge_opaque,{n}u,address,value);\n')
    a=re.search(r'inline void store_word_'+kind+r'\(State& state, std::uint32_t address,\s*std::uint32_t value\) \{',s)
    assert a;s=anchor(s,a[0],a[0]+f'\n    if(state.bridge_write){{state.bridge_write(state.bridge_opaque,{n}u,address,value);return;}}\n')
  (inc/f.name).write_text(s)
 dst=out/'steps';dst.mkdir(exist_ok=True)
 for f in steps.glob('steps_*.cpp'):
  s=f.read_text().replace('using namespace psprecomp;','using namespace prism_backend;').replace('<psprecomp/','<prism_backend/')
  # Exact emitted steps are retained; bridge implements arm11 support.
  (dst/f.name).write_text(s)
 assert len(list(dst.glob('steps_*.cpp')))>0
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('upstream',type=Path);p.add_argument('out',type=Path);p.add_argument('steps',type=Path);a=p.parse_args();prepare(a.upstream,a.out,a.steps)
