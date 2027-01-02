#!/usr/bin/env python3
"""Install opt-in native CitroGX paths into an isolated V1021.1 builder source.
No user ISO, assets or output binaries are copied into deliverables.
Default profile remains unchanged, all graphics experiment flags are optional.
"""
from pathlib import Path
import argparse,ast,os,shutil,subprocess,sys,tempfile
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('destination',type=Path);a=p.parse_args();src=a.source.resolve();dst=a.destination.resolve();here=Path(__file__).resolve().parent.parent
if dst.exists() or dst==src or dst.is_relative_to(src):raise SystemExit('Destination must be a fresh independent directory')
for rel in ('tools/build_psp_aot.py','platform/3ds-ben10/main.cpp','platform/3ds-ben10/CMakeLists.txt'):
 f=src/rel
 if not f.is_file() or f.is_symlink() or not f.resolve().is_relative_to(src):raise SystemExit('Expected local V1021.1 source: '+rel)
dst.parent.mkdir(parents=True,exist_ok=True)
with tempfile.TemporaryDirectory(prefix='cgx-source-',dir=dst.parent) as tmp:
 out=Path(tmp)/'source'
 # Never package the original owner data, private builds, Git metadata or
 # generated AOT. Runtime and source-code assets are copied from user source.
 shutil.copytree(src,out,symlinks=True,ignore=shutil.ignore_patterns('.git','.cache','build','generated','*.iso','*.ISO','*.r4m','*.r4s','*.cia','*.3dsx','*.elf','*.apc','*.apz'))
 for n in ('01','02','03','04','05','06','07'):
  subprocess.run([sys.executable,str(here/('CGX'+n)/'apply.py'),str(out)],check=True)
 f=out/'tools/build_psp_aot.py';b=f.read_bytes();nl='\r\n' if b'\r\n' in b else '\n';s=b.decode().replace('\r\n','\n')
 def replace(a,b):
  global s
  if s.count(a)!=1:raise ValueError('unexpected builder anchor: '+a)
  s=s.replace(a,b,1)
 replace('    args = parser.parse_args()', '''    parser.add_argument("--citrogx-differential",action="store_true",help="Separate experimental effect state delta candidate, requires CitroGX experimental")
    parser.add_argument("--citrogx-budget",action="store_true",help="Link opt-in submission budget diagnostic (CGX05); runtime flag still required")
    parser.add_argument("--citrogx-normal",action="store_true",help="Experimental V511 shader dead-normal elimination (CGX06)")
    parser.add_argument("--citrogx-specular",action="store_true",help="Experimental zero-specular shader branch (CGX07), requires --citrogx-normal")
    args = parser.parse_args()
    if args.citrogx_differential and not args.citrogx_experimental:parser.error("--citrogx-differential requires --citrogx-experimental")
    if args.citrogx_specular and not args.citrogx_normal:parser.error("--citrogx-specular requires --citrogx-normal")''')
 replace('    configure_key=[str(x) for x in configure_args]', '''    configure_args+=("-DPSP_CGX02="+("ON" if args.citrogx_experimental else "OFF"),
                     "-DPSP_CGX03="+("ON" if args.citrogx_experimental and not args.citrogx_differential else "OFF"),
                     "-DPSP_CGX04="+("ON" if args.citrogx_differential else "OFF"),
                     "-DPSP_CGX05="+("ON" if args.citrogx_budget else "OFF"),
                     "-DPSP_CGX06="+("ON" if args.citrogx_normal else "OFF"),
                     "-DPSP_CGX07="+("ON" if args.citrogx_specular else "OFF"))
    configure_key=[str(x) for x in configure_args]''')
 replace('    if args.citrogx_experimental: build_variant+="-cgx01"','''    if args.citrogx_experimental: build_variant+="-cgx04" if args.citrogx_differential else "-cgx01-02-03"
    if args.citrogx_budget: build_variant+="-cgx05"
    if args.citrogx_normal: build_variant+="-cgx06"
    if args.citrogx_specular: build_variant+="-cgx07"''')
 replace('    if args.citrogx_experimental: variant+="-cgx01-experimental"','''    if args.citrogx_experimental: variant+="-cgx04-experimental" if args.citrogx_differential else "-cgx01-02-03-experimental"
    if args.citrogx_budget: variant+="-cgx05-diagnostic"
    if args.citrogx_normal: variant+="-cgx06-experimental"
    if args.citrogx_specular: variant+="-cgx07-experimental"''')
 ast.parse(s);f.write_bytes(s.replace('\n',nl).encode());os.replace(out,dst)
print('Isolated CitroGX research source created:',dst)
print('Normal builder: unchanged defaults. Experimental flags: --citrogx-experimental [--citrogx-differential]. Additional independent flags: --citrogx-budget, --citrogx-normal [--citrogx-specular]. No command-packet path activated without explicit SD test flags; shader options select the experimental compiled shader only.')
