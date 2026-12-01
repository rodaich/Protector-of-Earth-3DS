"""Local PSP ISO inspection/extraction pipeline. Does not emulate PSP code."""
from __future__ import annotations
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor, as_completed
import hashlib, json, shutil, sys, struct, math, os
from iso9660 import Iso9660
ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))
from tools.inspect_r4_archive import inspect as inspect_r4
from tools.extract_r4m_textures import extract as extract_r4m_textures
from tools.extract_r4m_scene import extract as extract_r4m_scene
from tools.extract_r4m_vertices import extract as extract_r4m_vertices
from tools.extract_r4m_materials import extract as extract_r4m_materials
from tools.extract_r4m_mesh_candidates import export as export_r4m_mesh
from tools.split_r4m_candidate_obj import split_and_convert as split_r4m_obj
from tools.extract_r4s_audio import parse_r4s
from tools.inspect_psp_binary import inspect_psp_binary, PspBinaryError

def sha256(path: Path):
    h=hashlib.sha256()
    with path.open("rb") as f:
        for block in iter(lambda:f.read(1024*1024), b""): h.update(block)
    return h.hexdigest()

def validate_ppmg(path: Path):
    raw=Path(path).read_bytes()
    if len(raw)<16 or raw[:4]!=b"PPMG":
        raise ValueError(f"{path.name}: cabeçalho PPMG inválido")
    version,reserved=struct.unpack_from("<HH",raw,4)
    nv,nt=struct.unpack_from("<II",raw,8)
    if version!=1 or reserved!=0 or not (3<=nv<=4096) or not (1<=nt<=4096):
        raise ValueError(f"{path.name}: versão/contagens fora do contrato PPMG v1")
    expected=16+nv*32+nt*6
    if len(raw)!=expected:
        raise ValueError(f"{path.name}: tamanho {len(raw)} != esperado {expected}")
    for i in range(nv):
        values=struct.unpack_from("<8f",raw,16+i*32)
        if not all(math.isfinite(v) for v in values):
            raise ValueError(f"{path.name}: float não finito no vértice {i}")
    tri_start=16+nv*32
    for i in range(nt):
        indices=struct.unpack_from("<3H",raw,tri_start+i*6)
        if any(index>=nv for index in indices):
            raise ValueError(f"{path.name}: índice fora dos limites no triângulo {i}")
    return {"file":path.name,"vertices":nv,"triangles":nt,"bytes":len(raw)}

def run_pipeline(iso_path: Path, output: Path, progress=None):
    def notify(percent, stage, detail):
        if progress:
            progress(percent, stage, detail)
    iso_path=Path(iso_path).resolve(); output=Path(output).resolve()
    if not iso_path.is_file(): raise FileNotFoundError(iso_path)
    workspace=output/"workspace"
    if workspace.exists(): shutil.rmtree(workspace)
    workspace.mkdir(parents=True)
    (workspace/"decoded").mkdir(parents=True, exist_ok=True)
    notify(8, "LENDO ISO", "Extraindo estrutura UMD/ISO-9660")
    reader=Iso9660(iso_path)
    try: files=reader.extract(workspace/"umd")
    finally: reader.close()
    notify(18, "ISO EXTRAÍDA", f"{len(files)} arquivos encontrados")
    paths={x["path"].upper():x for x in files}
    required=["PSP_GAME/PARAM.SFO","PSP_GAME/SYSDIR/EBOOT.BIN"]
    missing=[p for p in required if p not in paths]
    usrdir=workspace/"umd"/"PSP_GAME"/"USRDIR"
    eboot_path=workspace/"umd"/"PSP_GAME"/"SYSDIR"/"EBOOT.BIN"
    executable_report=None
    if eboot_path.is_file():
        try:
            executable_report=inspect_psp_binary(eboot_path)
        except (OSError, ValueError, struct.error) as exc:
            executable_report={"file":"EBOOT.BIN","format":"unparsed","loadable":False,"error":str(exc)}
    archive_reports=[]
    archives=sorted((p for p in usrdir.iterdir() if p.is_file() and p.suffix.lower() in (".r4m",".r4s")),key=lambda p:p.name.lower()) if usrdir.exists() else []
    def analyze_archive(archive, archive_index):
        kind = archive.suffix.lower()
        if kind == ".r4s":
            archive_root = workspace / "r4s" / archive.stem
            blocks = archive_root / "r4s_blocks"
        else:
            archive_root = workspace / "decoded" / (archive.stem + kind)
            blocks = archive_root
        # Every archive gets a private extraction directory. R4S keeps the
        # r4s_blocks subfolder expected by parse_r4s(), preventing races.
        item = {"file": str(archive.relative_to(workspace)), "size": archive.stat().st_size,
                "sha256": sha256(archive), "container_status": "not_checked"}
        try:
            parsed = inspect_r4(archive, blocks)
            report_path = workspace / "decoded" / (archive.name + ".json")
            report_path.write_text(json.dumps(parsed, indent=2, ensure_ascii=False), encoding="utf-8")
            item.update({"container_status": "BIGB_VALIDATED",
                         "description": parsed["header"]["description"],
                         "file_info_bytes": parsed["blocks"]["file_info"]["decompressed_size"],
                         "relocation_entries": parsed["blocks"]["relocations"]["entry_count"],
                         "decoded_blocks": str(blocks.relative_to(workspace))})
            if kind == ".r4m":
                out = workspace / "decoded" / (archive.stem + "_textures")
                manifest = extract_r4m_textures(blocks / "file_info.bin", blocks / "relocations.bin", out)
                item["texture_records_extracted"] = manifest.get("texture_count", 0)
                item["texture_output"] = str(out.relative_to(workspace))
                scene_out = workspace / "decoded" / (archive.stem + "_scene")
                scene = extract_r4m_scene(blocks / "file_info.bin", blocks / "relocations.bin", scene_out)
                item["scene_instances"] = scene.get("instance_count", 0)
                vertices_out = workspace / "decoded" / (archive.stem + "_vertices")
                vertices = extract_r4m_vertices(blocks / "file_info.bin", blocks / "relocations.bin", vertices_out)
                item["candidate_vertex_streams"] = vertices.get("instance_streams_exported", 0)
                item["candidate_vertices"] = vertices.get("total_candidate_vertices", 0)
                materials_out = workspace / "decoded" / (archive.stem + "_materials")
                materials = extract_r4m_materials(blocks / "file_info.bin", blocks / "relocations.bin", materials_out)
                mesh_out = workspace / "decoded" / (archive.stem + "_mesh_candidates")
                mesh = export_r4m_mesh(blocks / "file_info.bin", blocks / "relocations.bin", mesh_out,
                    materials_out / "material_texture_map.json", out / "textures_manifest.json", out)
                item["candidate_mesh_objects"] = mesh.get("object_count", 0)
                item["candidate_triangles_hypothesis"] = mesh.get("candidate_triangle_count", 0)
                ppmg_out = workspace / "decoded" / (archive.stem + "_ppmg_candidates")
                ppmg = split_r4m_obj(mesh_out / "scene_candidate.obj", ppmg_out)
                item["ppmg_converted"] = ppmg.get("converted_count", 0)
                item["ppmg_skipped"] = ppmg.get("skipped_count", 0)
                ppmg_files = sorted(ppmg_out.glob("*.ppmg"))
                validated = [validate_ppmg(p) for p in ppmg_files]
                item["ppmg_validated"] = len(validated)
                item["ppmg_validation"] = validated
                item["mesh_status"] = "HYPOTHESIS_ONLY_NOT_GAME_VALIDATED"
                item["candidate_asset_output"] = str(ppmg_out.relative_to(workspace))
            elif kind == ".r4s":
                out = archive_root / "audio"
                manifest = parse_r4s(archive, out)
                item["audio_payloads_extracted"] = manifest.get("wave_record_count", 0)
                item["audio_output"] = str(out.relative_to(workspace))
        except (OSError, ValueError, KeyError, struct.error) as exc:
            item["container_status"] = "ERROR"
            item["error"] = str(exc)
        return item

    # Resource archives are independent once each receives its own workspace.
    # A small worker cap improves throughput without flooding RAM/disk.
    worker_count = max(1, min(4, os.cpu_count() or 2))
    archive_reports_by_index = {}
    completed_count = 0
    with ThreadPoolExecutor(max_workers=worker_count) as executor:
        future_map = {
            executor.submit(analyze_archive, archive, index): (index, archive)
            for index, archive in enumerate(archives)
        }
        for future in as_completed(future_map):
            index, archive = future_map[future]
            archive_reports_by_index[index] = future.result()
            completed_count += 1
            pct = 20 + int(30 * completed_count / max(1, len(archives)))
            notify(pct, "ANALISANDO RECURSOS",
                   f"{completed_count}/{len(archives)} · {archive.name} · {worker_count} tarefas simultâneas")
    archive_reports = [archive_reports_by_index[i] for i in range(len(archives))]
    notify(52, "INVENTÁRIO CONCLUÍDO", f"{len(archive_reports)} arquivos R4 analisados")
    report={
      "schema":"ben10-psp-iso-analysis-v1","source":{"name":iso_path.name,"size":iso_path.stat().st_size,"sha256":sha256(iso_path)},
      "format":"ISO-9660 Primary Volume Descriptor / PSP UMD (2048-byte sectors)",
      "extracted_file_count":len(files),"required_files":{p:p in paths for p in required},
      "missing_required":missing,
      "executables":{"EBOOT.BIN":"present" if required[1] in paths else "absent",
        "static_analysis":executable_report,
        "note":"MIPS/PRX structures are inventoried only. A decrypted ELF, import/NID resolution and runtime API mapping are required before native porting."},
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
