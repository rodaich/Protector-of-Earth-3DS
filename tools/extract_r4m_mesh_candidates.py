#!/usr/bin/env python3
"""Export candidate R4M vertex buffers as OBJ triangle-strip hypotheses.

Vertex layout hypothesis: uint16 UV pair at +0, RGBA8 at +4, float32 XYZ at +8,
stride 20. Faces are generated as alternating-winding triangle strips only as
a testable hypothesis. Material records are cross-referenced to extracted
texture PNGs when the manifests are supplied. This is NOT a validated mesh
decoder until strip topology, UV scaling and transforms are checked in-game.
"""
from __future__ import annotations
import argparse, json, math, pathlib, struct, os

def triangle_area2(a,b,c):
    ab=[b[i]-a[i] for i in range(3)]
    ac=[c[i]-a[i] for i in range(3)]
    cross=(ab[1]*ac[2]-ab[2]*ac[1],ab[2]*ac[0]-ab[0]*ac[2],ab[0]*ac[1]-ab[1]*ac[0])
    return sum(x*x for x in cross)

def load_optional(path):
    return json.loads(path.read_text(encoding="utf-8")) if path else None

def export(file_info_path, relocation_path, out_dir, material_map_path=None,
           texture_manifest_path=None, texture_dir=None, uv_divisor=65535.0):
    fi=file_info_path.read_bytes()
    rb=relocation_path.read_bytes()
    if len(rb)%4: raise ValueError("relocation stream is not uint32 aligned")
    words=struct.unpack("<"+"I"*(len(rb)//4),rb)
    material_map=load_optional(material_map_path)
    texture_manifest=load_optional(texture_manifest_path)
    instance_material={}
    if material_map:
        for row in material_map.get("instances",[]):
            instance_material[row.get("instance_offset")]=row
    texture_by_offset={}
    if texture_manifest:
        for t in texture_manifest.get("textures",[]):
            texture_by_offset[t.get("record_offset")]=t
    out_dir.mkdir(parents=True,exist_ok=True)
    mtl_lines=["# Sample-derived material links. Shader/blend/UV state not decoded."]
    material_names={}
    objects=[]
    total_vertices=0
    total_faces=0
    skipped=[]
    obj_path=out_dir/"scene_candidate.obj"
    with obj_path.open("w",encoding="utf-8",newline="\n") as objf:
        objf.write("# Candidate R4M geometry. Triangle-strip topology is a hypothesis.\n")
        objf.write("mtllib scene_candidate.mtl\n")
        vertex_base=1
        for i,value in enumerate(words):
            if value!=0x80000008: continue
            if i+1>=len(words): continue
            node=words[i+1]
            if node+0x30>len(fi): continue
            object_offset=struct.unpack_from("<I",fi,node+0x2c)[0]
            if object_offset+0x30>len(fi): continue
            name=fi[object_offset+0x10:object_offset+0x20].split(b"\0",1)[0].decode("ascii","replace") or "unnamed"
            mesh=struct.unpack_from("<I",fi,object_offset+0x20)[0]
            if mesh+0x44>len(fi):
                skipped.append({"name":name,"reason":"mesh header out of bounds"}); continue
            vertex_ptr,vertex_count=struct.unpack_from("<2I",fi,mesh+0x3c)
            if not (3<=vertex_count<=4096 and vertex_ptr+vertex_count*20<=len(fi)):
                skipped.append({"name":name,"reason":"vertex pointer/count invalid","vertex_count":vertex_count}); continue
            verts=[]
            valid=True
            for n in range(vertex_count):
                off=vertex_ptr+n*20
                uv=struct.unpack_from("<2H",fi,off)
                rgba=tuple(fi[off+4:off+8])
                xyz=struct.unpack_from("<3f",fi,off+8)
                if not all(math.isfinite(v) and abs(v)<100000 for v in xyz):
                    valid=False; break
                verts.append((xyz,uv,rgba))
            if not valid:
                skipped.append({"name":name,"reason":"invalid float position"}); continue
            faces=[]
            for n in range(2,vertex_count):
                tri=(n-2,n-1,n) if n%2==0 else (n-1,n-2,n)
                if len(set(tri))<3: continue
                if triangle_area2(verts[tri[0]][0],verts[tri[1]][0],verts[tri[2]][0])<1e-10: continue
                faces.append(tri)
            row=instance_material.get(node,{})
            material_offset=row.get("material_offset")
            texture_offset=row.get("texture_offset") if row.get("texture_linked") else None
            material_name=f"mat_{material_offset:08x}" if isinstance(material_offset,int) else "mat_unmapped"
            if material_name not in material_names:
                material_names[material_name]=True
                mtl_lines.extend([f"newmtl {material_name}","Kd 1.0 1.0 1.0","d 1.0"])
                tex=texture_by_offset.get(texture_offset) if texture_offset is not None else None
                if tex and texture_dir:
                    variants=tex.get("variants",[])
                    variant=next((v for v in variants if v.get("layout")=="psp_swizzled" and (v.get("nibble_low_first") is True or v.get("nibble_low_first") is None)),None)
                    if variant is None: variant=next((v for v in variants if v.get("layout")=="linear"),None)
                    if variant:
                        image_path=texture_dir/variant["png"]
                        if image_path.exists():
                            rel=os.path.relpath(image_path,out_dir).replace("\\","/")
                            mtl_lines.append(f"map_Kd {rel}")
                mtl_lines.append("")
            safe_name="".join(c if c.isalnum() or c in "_-" else "_" for c in name)
            objf.write(f"\no {safe_name}_{len(objects):03d}\nusemtl {material_name}\n")
            for xyz,uv,rgba in verts:
                objf.write(f"v {xyz[0]:.9g} {xyz[1]:.9g} {xyz[2]:.9g}\n")
            for xyz,uv,rgba in verts:
                objf.write(f"vt {uv[0]/uv_divisor:.9g} {uv[1]/uv_divisor:.9g}\n")
            for a,b,c in faces:
                ia,ib,ic=(vertex_base+a,vertex_base+b,vertex_base+c)
                ta,tb,tc=ia,ib,ic
                objf.write(f"f {ia}/{ta} {ib}/{tb} {ic}/{tc}\n")
            objects.append({"name":name,"instance_offset":node,"object_offset":object_offset,
                "mesh_header_offset":mesh,"vertex_data_offset":vertex_ptr,"vertex_count":vertex_count,
                "candidate_triangle_count":len(faces),"material_offset":material_offset,
                "texture_offset":texture_offset,"uv_divisor":uv_divisor})
            vertex_base+=vertex_count
            total_vertices+=vertex_count
            total_faces+=len(faces)
    (out_dir/"scene_candidate.mtl").write_text("\n".join(mtl_lines),encoding="utf-8")
    report={"format":"ben10-r4m-mesh-hypothesis-v1","vertex_stride":20,
        "vertex_fields":{"uv_candidate":"uint16x2 @ +0","rgba_candidate":"rgba8 @ +4","position":"float32x3 @ +8"},
        "uv_divisor":uv_divisor,"topology_hypothesis":"triangle strip with alternating winding; degenerate triangles skipped",
        "object_count":len(objects),"vertex_count":total_vertices,"candidate_triangle_count":total_faces,
        "objects":objects,"skipped":skipped,
        "limitations":["Triangle-strip topology is an unverified hypothesis; no original draw-call trace has been matched.",
          "UV scaling is a candidate normalization, not a confirmed GE texture-coordinate conversion.",
          "Object transforms, normals, blend modes, lighting and collision are not reconstructed.",
          "The first four bytes are interpreted as two uint16 UV candidates based on ranges and stride, pending binary/render validation."]}
    (out_dir/"mesh_hypothesis_report.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
    return report

def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--file-info",type=pathlib.Path,required=True)
    ap.add_argument("--relocations",type=pathlib.Path,required=True)
    ap.add_argument("--out",type=pathlib.Path,default=pathlib.Path("r4m_mesh_candidates"))
    ap.add_argument("--material-map",type=pathlib.Path)
    ap.add_argument("--texture-manifest",type=pathlib.Path)
    ap.add_argument("--texture-dir",type=pathlib.Path)
    ap.add_argument("--uv-divisor",type=float,default=65535.0)
    a=ap.parse_args()
    r=export(a.file_info,a.relocations,a.out,a.material_map,a.texture_manifest,a.texture_dir,a.uv_divisor)
    print(json.dumps({k:r[k] for k in ("object_count","vertex_count","candidate_triangle_count")},indent=2))
if __name__=="__main__": main()
