"""Local PSP ISO inspection/extraction pipeline. Does not emulate PSP code."""
from __future__ import annotations
from pathlib import Path
import hashlib, json, shutil, sys, struct
from iso9660 import Iso9660
ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from tools.inspect_r4_archive import inspect as inspect_r4
from tools.extract_r4m_textures import extract as extract_r4m_textures
from tools.extract_r4s_audio import parse_r4s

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
    (workspace/"decoded").mkdir(parents=True, exist_ok=True)
    reader=Iso9660(iso_path)
    try: files=reader.extract(workspace/"umd")
    finally: reader.close()
    paths={x["path"].upper():x for x in files}
    required=["PSP_GAME/PARAM.SFO","PSP_GAME/SYSDIR/EBOOT.BIN"]
    missing=[p for p in required if p not in paths]
    usrdir=workspace/"umd"/"PSP_GAME"/"USRDIR"
    archive_reports=[]
    archives=sorted((p for p in usrdir.iterdir() if p.is_file() and p.suffix.lower() in (".r4m",".r4s")),key=lambda p:p.name.lower()) if usrdir.exists() else []
    for archive in archives:
        kind=archive.suffix.lower()
        archive_root=workspace/"decoded"/(archive.stem+kind)
        blocks=(workspace/"r4s"/"r4s_blocks") if kind==".r4s" else archive_root
        report_path=workspace/"decoded"/(archive.name+".json")
        item={"file":str(archive.relative_to(workspace)),"size":archive.stat().st_size,
              "sha256":sha256(archive),"container_status":"not_checked"}
        try:
            parsed=inspect_r4(archive,blocks)
            report_path.write_text(json.dumps(parsed,indent=2,ensure_ascii=False),encoding="utf-8")
            item.update({"container_status":"BIGB_VALIDATED","description":parsed["header"]["description"],
                         "file_info_bytes":parsed["blocks"]["file_info"]["decompressed_size"],
                         "relocation_entries":parsed["blocks"]["relocations"]["entry_count"],
                         "decoded_blocks":str(blocks.relative_to(workspace))})
            if kind==".r4m":
                out=workspace/"decoded"/(archive.stem+"_textures")
                manifest=extract_r4m_textures(blocks/"file_info.bin",blocks/"relocations.bin",out)
                item["texture_records_extracted"]=manifest.get("texture_count",0)
                item["texture_output"]=str(out.relative_to(workspace))
            elif kind==".r4s":
                out=workspace/"r4s"/"r4s_audio"
                manifest=parse_r4s(archive,out)
                item["audio_payloads_extracted"]=manifest.get("wave_record_count",0)
                item["audio_output"]=str(out.relative_to(workspace))
        except (OSError, ValueError, KeyError, struct.error) as exc:
            item["container_status"]="ERROR"
            item["error"]=str(exc)
        archive_reports.append(item)
    report={
      "schema":"ben10-psp-iso-analysis-v1","source":{"name":iso_path.name,"size":iso_path.stat().st_size,"sha256":sha256(iso_path)},
      "format":"ISO-9660 Primary Volume Descriptor / PSP UMD (2048-byte sectors)",
      "extracted_file_count":len(files),"required_files":{p:p in paths for p in required},
      "missing_required":missing,
      "executables":{"EBOOT.BIN":"present" if required[1] in paths else "absent",
        "note":"PSP EBOOT.BIN is MIPS/PRX and may be encrypted; it is not executable ARM11 code."},
      "r4_archives":archive_reports,"files":files,
      "pipeline_status":"ISO_EXTRAIDO_E_INVENTARIADO" if not missing else "ISO_INCOMPLETO",
      "build_status":"NOT_BUILDABLE_AS_3DS_GAME",
      "limitations":["The ISO reader extracts ISO-9660 only; CSO/compressed images are not supported.",
        "BIGB/HVS-LZ parsing and sample-proven R4M texture extraction are implemented, but relocation application is not.",
        "R4S payloads are extracted raw; the game's 4-bit audio codec has not been identified/decoded.",
        "Candidate geometry topology, transforms, animation, collision, scripts and gameplay are not yet reconstructed.",
        "This stage does not translate MIPS/PSP instructions to ARM11 and does not create a playable CIA/3DSX.",
        "The original image remains local and is not uploaded."]
    }
    output.mkdir(parents=True,exist_ok=True)
    (output/"analysis-report.json").write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding="utf-8")
    (output/"files.sha256").write_text("\n".join(f'{sha256(workspace/"umd"/x["path"])}  {x["path"]}' for x in files),encoding="utf-8")
    return report
