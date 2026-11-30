"""Local PSP ISO inspection/extraction pipeline. Does not emulate PSP code."""
from __future__ import annotations
from pathlib import Path
import hashlib, json, shutil, subprocess, sys
from iso9660 import Iso9660, IsoError

def sha256(path: Path):
    h=hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda:f.read(1024*1024), b""): h.update(block)
    return h.hexdigest()

def run_pipeline(iso_path: Path, output: Path):
    iso_path=Path(iso_path).resolve(); output=Path(output).resolve()
    if not iso_path.is_file(): raise FileNotFoundError(iso_path)
    workspace=output/"workspace"
    if workspace.exists(): shutil.rmtree(workspace)
    workspace.mkdir(parents=True)
    reader=Iso9660(iso_path)
    try: files=reader.extract(workspace/"umd")
    finally: reader.close()
    paths={x["path"].upper():x for x in files}
    required=["PSP_GAME/PARAM.SFO","PSP_GAME/SYSDIR/EBOOT.BIN"]
    missing=[p for p in required if p not in paths]
    usrdir=workspace/"umd"/"PSP_GAME"/"USRDIR"
    r4_reports=[]
    if usrdir.exists():
        for archive in sorted(list(usrdir.glob("*.r4m"))+list(usrdir.glob("*.r4s"))):
            r4_reports.append({"file":str(archive.relative_to(workspace)),"size":archive.stat().st_size,"sha256":sha256(archive),"status":"inventariado"})
    report={
      "schema":"ben10-psp-iso-analysis-v1","source":{"name":iso_path.name,"size":iso_path.stat().st_size,"sha256":sha256(iso_path)},
      "format":"ISO-9660 / PSP UMD (setor 2048)","extracted_file_count":len(files),
      "required_files":{p: p in paths for p in required},"missing_required":missing,
      "executables":{"EBOOT.BIN":"presente" if required[1] in paths else "ausente","note":"EBOOT.BIN de PSP costuma conter PRX/ELF MIPS e pode estar criptografado; não é código ARM para 3DS."},
      "r4_archives":r4_reports,
      "files":files,
      "pipeline_status":"ISO_EXTRAIDO_E_INVENTARIADO" if not missing else "ISO_INCOMPLETO",
      "build_status":"NOT_BUILDABLE_AS_3DS_GAME",
      "limitations":["Este estágio valida e extrai ISO-9660, não recompila instruções MIPS para ARM11.",
        "Os arquivos R4M/R4S são inventariados; cada codec, relocation e estrutura precisa de decoder confirmado.",
        "Não gera CIA/3DSX jogável. Isso exige runtime nativo completo, assets convertidos e sistemas de jogo validados.",
        "A imagem original permanece local e não é enviada ao GitHub."]
    }
    output.mkdir(parents=True,exist_ok=True)
    (output/"analysis-report.json").write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding="utf-8")
    (output/"files.sha256").write_text("\n".join(f'{x["sha256"]}  {x["path"]}' for x in []),encoding="utf-8")
    return report
