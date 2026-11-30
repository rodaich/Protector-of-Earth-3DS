#!/usr/bin/env python3
"""Ben 10: Protector of Earth 3DS - local ISO analyzer."""
from pathlib import Path
import argparse, json
from pipeline import run_pipeline

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("iso",type=Path,help="ISO original do PSP, obtido legalmente")
    ap.add_argument("-o","--output",type=Path,default=Path("Ben10_Recompiler_Output"))
    args=ap.parse_args()
    report=run_pipeline(args.iso,args.output)
    print(json.dumps({k:report[k] for k in ("pipeline_status","build_status","extracted_file_count","missing_required")},indent=2,ensure_ascii=False))
    print(f"Relatório: {args.output.resolve()/'analysis-report.json'}")
    if report["missing_required"]: raise SystemExit(2)
    print("Extração concluída. Esta versão ainda não produz um port jogável nem CIA.")

if __name__=="__main__": main()
