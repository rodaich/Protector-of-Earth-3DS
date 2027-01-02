#!/usr/bin/env python3
"""Build a disposable CitroGX software PICA test harness, then compare the two SHBINs.
This host model is source-backed but not proof of hardware FPS/bit-exact rasterization."""
import argparse, subprocess, tempfile, shutil
from pathlib import Path
from rewrite_shader import rewrite
p=argparse.ArgumentParser();p.add_argument('--shader',type=Path,required=True);p.add_argument('--citrogx',type=Path,required=True);p.add_argument('--picasso',type=Path,required=True);a=p.parse_args()
here=Path(__file__).resolve().parent
with tempfile.TemporaryDirectory(prefix='cgx06-model-') as td:
 d=Path(td);orig=d/'original.v.pica';opt=d/'optimized.v.pica'
 orig.write_bytes(a.shader.read_bytes());opt.write_bytes(rewrite(orig.read_bytes()))
 subprocess.run([str(a.picasso.resolve()),'-o',str(d/'original.shbin'),'-h',str(d/'shader_layout.h'),str(orig)],check=True)
 subprocess.run([str(a.picasso.resolve()),'-o',str(d/'optimized.shbin'),'-h',str(d/'opt_layout.h'),str(opt)],check=True)
 assert (d/'shader_layout.h').read_bytes()==(d/'opt_layout.h').read_bytes(),'shader uniform ABI changed'
 # All translation units use the same exposed copy of the MIT host model.
 # This only changes access-specifiers in the test, not interpreter behavior.
 for n in ['pica.hpp','pica_parts.hpp','pica_vertex.cpp','shader.cpp','3ds.h']:
  shutil.copy2(a.citrogx/'host'/n,d/n)
 h=d/'pica.hpp';s=h.read_text();assert s.count('private:')==2;h.write_text(s.replace('private:','public:'))
 subprocess.run(['g++','-O2','-std=c++20','-fno-fast-math','-ffp-contract=off','-ffunction-sections','-fdata-sections','-I',str(d),str(here/'test_shader.cpp'),str(d/'pica_vertex.cpp'),str(d/'shader.cpp'),'-Wl,--gc-sections','-o',str(d/'test')],check=True)
 subprocess.run([str(d/'test'),str(d/'original.shbin'),str(d/'optimized.shbin')],check=True)
