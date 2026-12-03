#!/usr/bin/env python3
"""Package a locally built Ben 10 ARM11 ELF as a CIA using Project_CTR makerom.

This tool deliberately requires an explicit, reviewed RSF supplied by the
builder/user. It never invents service permissions or a Title ID.
"""
from __future__ import annotations
import argparse
import shutil
import subprocess
import sys
from pathlib import Path

def main() -> int:
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--elf",required=True,type=Path)
    p.add_argument("--smdh",required=True,type=Path)
    p.add_argument("--rsf",required=True,type=Path)
    p.add_argument("--makerom",default="makerom")
    p.add_argument("--output",required=True,type=Path)
    p.add_argument("--banner",type=Path)
    p.add_argument("--logo",type=Path)
    p.add_argument("--major",type=int,default=0)
    p.add_argument("--minor",type=int,default=1)
    p.add_argument("--micro",type=int,default=0)
    args=p.parse_args()
    for label,path in (("ELF",args.elf),("SMDH",args.smdh),("RSF",args.rsf)):
        if not path.is_file() or path.stat().st_size==0:
            p.error(f"{label} file is missing or empty: {path}")
    for label,path in (("banner",args.banner),("logo",args.logo)):
        if path is not None and (not path.is_file() or path.stat().st_size==0):
            p.error(f"{label} file is missing or empty: {path}")
    if any(v<0 or v>255 for v in (args.major,args.minor,args.micro)):
        p.error("Version components must each be between 0 and 255.")
    makerom=shutil.which(args.makerom) or (str(Path(args.makerom).resolve()) if Path(args.makerom).is_file() else None)
    if not makerom:
        p.error(f"makerom executable not found: {args.makerom}. Install Project_CTR makerom and pass --makerom.")
    args.output.parent.mkdir(parents=True,exist_ok=True)
    cmd=[makerom,"-f","cia","-target","t","-exefslogo","-o",str(args.output.resolve()),
         "-elf",str(args.elf.resolve()),"-rsf",str(args.rsf.resolve()),
         "-icon",str(args.smdh.resolve()),
         "-major",str(args.major),"-minor",str(args.minor),"-micro",str(args.micro)]
    if args.banner: cmd += ["-banner",str(args.banner.resolve())]
    if args.logo: cmd += ["-logo",str(args.logo.resolve())]
    print("Running makerom with the explicitly supplied RSF; review its service and filesystem permissions.")
    completed=subprocess.run(cmd,check=False)
    if completed.returncode:
        print(f"makerom failed with exit code {completed.returncode}",file=sys.stderr)
        return completed.returncode or 1
    if not args.output.is_file() or args.output.stat().st_size==0:
        print("makerom returned success but no CIA was produced.",file=sys.stderr)
        return 1
    print(f"CIA created: {args.output.resolve()} ({args.output.stat().st_size} bytes)")
    return 0
if __name__=="__main__":
    raise SystemExit(main())
