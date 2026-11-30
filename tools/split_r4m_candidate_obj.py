#!/usr/bin/env python3
"""Split the R4M candidate OBJ by object and convert each object to PPMG v1.

This is a bridge for testing individual extracted R4M object candidates in the
Citro3D harness. It preserves positions/UVs/faces from the candidate OBJ and
lets the existing converter calculate normals. The source OBJ topology remains
a triangle-strip hypothesis, not a validated original mesh.
"""
from __future__ import annotations
import argparse, json, pathlib, re
try:
    from tools.obj_to_ppmg import convert_obj, ObjError
except ModuleNotFoundError:
    from obj_to_ppmg import convert_obj, ObjError

def safe_name(value: str) -> str:
    return re.sub(r"[^A-Za-z0-9_.-]+","_",value).strip("._") or "object"

def split_and_convert(source: pathlib.Path, out_dir: pathlib.Path, scale: float=1.0,
                      keep_obj: bool=True, selected: str|None=None) -> dict:
    if not source.is_file() or source.is_symlink():
        raise ValueError("candidate OBJ must be a regular file")
    positions=[]; uvs=[]; objects=[]; current=None
    def finish():
        nonlocal current
        if current is None: return
        current["positions"]=positions[current["v_start"]:]
        current["uvs"]=uvs[current["vt_start"]:]
        if current["faces"] and current["positions"]:
            objects.append(current)
        current=None
    for line_no,line in enumerate(source.read_text(encoding="utf-8").splitlines(),1):
        parts=line.strip().split()
        if not parts or parts[0].startswith("#"): continue
        tag=parts[0]; vals=parts[1:]
        if tag=="o":
            finish()
            name=vals[0] if vals else f"object_{len(objects):03d}"
            current={"name":name,"v_start":len(positions),"vt_start":len(uvs),"faces":[],"material":None}
        elif tag=="v":
            if len(vals)<3: raise ValueError(f"line {line_no}: malformed vertex")
            positions.append(tuple(float(x) for x in vals[:3]))
        elif tag=="vt":
            if len(vals)<2: raise ValueError(f"line {line_no}: malformed UV")
            uvs.append(tuple(float(x) for x in vals[:2]))
        elif tag=="usemtl" and current is not None:
            current["material"]=vals[0] if vals else None
        elif tag=="f" and current is not None:
            face=[]
            for token in vals:
                fields=token.split("/")
                vi=int(fields[0]); ti=int(fields[1]) if len(fields)>1 and fields[1] else None
                local_v=vi-1-current["v_start"]
                local_t=ti-1-current["vt_start"] if ti is not None else None
                if local_v<0 or local_v>=len(positions)-current["v_start"]:
                    raise ValueError(f"line {line_no}: vertex index crosses object boundary")
                if local_t is not None and (local_t<0 or local_t>=len(uvs)-current["vt_start"]):
                    raise ValueError(f"line {line_no}: UV index crosses object boundary")
                face.append((local_v,local_t))
            current["faces"].append(face)
    finish()
    out_dir.mkdir(parents=True,exist_ok=True)
    source_dir=out_dir/"obj_sources"
    if keep_obj: source_dir.mkdir(exist_ok=True)
    records=[]
    for index,item in enumerate(objects):
        if selected and item["name"]!=selected: continue
        stem=f"{safe_name(item['name'])}_{index:03d}"
        obj_path=(source_dir/(stem+".obj")) if keep_obj else (out_dir/(stem+".obj"))
        with obj_path.open("w",encoding="utf-8",newline="\n") as f:
            f.write(f"o {stem}\n")
            for v in item["positions"]: f.write(f"v {v[0]:.9g} {v[1]:.9g} {v[2]:.9g}\n")
            for uv in item["uvs"]: f.write(f"vt {uv[0]:.9g} {uv[1]:.9g}\n")
            for face in item["faces"]:
                tokens=[]
                for vi,ti in face:
                    tokens.append(f"{vi+1}/{ti+1}" if ti is not None else str(vi+1))
                f.write("f "+" ".join(tokens)+"\n")
        ppmg_path=out_dir/(stem+".ppmg")
        try:
            stats=convert_obj(obj_path,ppmg_path,scale=scale,center=True)
        except ObjError as exc:
            records.append({"name":item["name"],"source_obj":str(obj_path),"status":"skipped","reason":str(exc)})
            continue
        records.append({"name":item["name"],"source_obj":str(obj_path),"ppmg":ppmg_path.name,
                        "material":item.get("material"),
                        "vertices":stats["vertices"],"triangles":stats["triangles"],"bytes":stats["bytes"],"status":"converted"})
        if not keep_obj: obj_path.unlink(missing_ok=True)
    report={"format":"r4m-candidate-objects-to-ppmg-v1","source_obj":source.name,
      "topology_note":"Input faces inherit the unverified triangle-strip hypothesis from the R4M candidate exporter.",
      "object_count":len(records),"converted_count":sum(1 for x in records if x["status"]=="converted"),
      "skipped_count":sum(1 for x in records if x["status"]=="skipped"),"scale":scale,"objects":records}
    (out_dir/"ppmg_manifest.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
    return report

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("input",type=pathlib.Path)
    ap.add_argument("--out",type=pathlib.Path,default=pathlib.Path("r4m_ppmg"))
    ap.add_argument("--scale",type=float,default=1.0)
    ap.add_argument("--select",help="convert only objects with this exact object name")
    ap.add_argument("--no-obj",action="store_true",help="do not retain split OBJ source files")
    a=ap.parse_args()
    r=split_and_convert(a.input,a.out,a.scale,not a.no_obj,a.select)
    print(json.dumps({k:r[k] for k in ("object_count","converted_count","skipped_count")},indent=2))
if __name__=="__main__": main()
