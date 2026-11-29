#!/usr/bin/env python3
"""Export candidate R4M vertex buffers as a colored PLY point cloud.

For the 11_01.r4m sample, common object descriptors point to a vertex stream
with 20-byte records: 4 opaque bytes, 4 RGBA-like color bytes and 3 float32
position components. This exports points only. It does not invent triangle
indices, normals or a renderable mesh.
"""
from __future__ import annotations
import argparse, hashlib, json, math, pathlib, struct

def extract(fi_path: pathlib.Path, rel_path: pathlib.Path, out_dir: pathlib.Path) -> dict:
    fi=fi_path.read_bytes(); rb=rel_path.read_bytes()
    if len(rb)%4: raise ValueError("relocation block is not uint32 aligned")
    words=struct.unpack("<"+"I"*(len(rb)//4),rb)
    streams=[]; skipped=[]
    for i,value in enumerate(words):
        if value!=0x80000008: continue
        if i+1>=len(words): raise ValueError("truncated instance relocation")
        node=words[i+1]
        if node+0x30>len(fi): skipped.append({"relocation":i,"reason":"node out of bounds"}); continue
        obj=struct.unpack_from("<12I",fi,node)[11]
        if obj+0x30>len(fi): skipped.append({"relocation":i,"reason":"object out of bounds"}); continue
        name=fi[obj+0x10:obj+0x20].split(b"\0",1)[0].decode("ascii","replace")
        mesh=struct.unpack_from("<I",fi,obj+0x20)[0]
        if mesh+0x44>len(fi): skipped.append({"relocation":i,"name":name,"reason":"mesh header out of bounds"}); continue
        vertex_ptr,vertex_count=struct.unpack_from("<2I",fi,mesh+0x3c)
        if not (1<=vertex_count<=4096 and vertex_ptr+vertex_count*20<=len(fi)):
            skipped.append({"relocation":i,"name":name,"reason":"vertex pointer/count outside safety bounds","vertex_ptr":vertex_ptr,"vertex_count":vertex_count}); continue
        verts=[]
        valid=True
        for n in range(vertex_count):
            off=vertex_ptr+n*20
            uv=struct.unpack_from("<2H",fi,off)
            rgba=tuple(fi[off+4:off+8])
            xyz=struct.unpack_from("<3f",fi,off+8)
            if not all(math.isfinite(c) and abs(c)<100000 for c in xyz):
                valid=False; break
            verts.append({"position":xyz,"rgba":rgba,"uv_u16":uv[0],"uv_v16":uv[1]})
        if not valid:
            skipped.append({"relocation":i,"name":name,"reason":"non-finite or out-of-range position"}); continue
        streams.append({"relocation_index":i,"instance_offset":node,"object_offset":obj,"name":name,
                        "mesh_header_offset":mesh,"vertex_data_offset":vertex_ptr,"vertex_count":vertex_count,"vertices":verts})
    out_dir.mkdir(parents=True,exist_ok=True)
    total=sum(x["vertex_count"] for x in streams)
    ply=out_dir/"r4m_scene_points.ply"
    with ply.open("w",encoding="ascii",newline="\n") as f:
        f.write("ply\nformat ascii 1.0\n")
        f.write(f"element vertex {total}\n")
        f.write("property float x\nproperty float y\nproperty float z\n")
        f.write("property uchar red\nproperty uchar green\nproperty uchar blue\nproperty uchar alpha\n")
        f.write("property ushort u_raw\nproperty ushort v_raw\nproperty uint object_id\nend_header\n")
        for object_id,stream in enumerate(streams):
            for v in stream["vertices"]:
                x,y,z=v["position"]; r,g,b,a=v["rgba"]
                f.write(f"{x:.7g} {y:.7g} {z:.7g} {r} {g} {b} {a} {v['uv_u16']} {v['uv_v16']} {object_id}\n")
    report={"format":"ben10-r4m-vertex-point-cloud-v1","file_info_sha256":hashlib.sha256(fi).hexdigest(),
      "relocations_sha256":hashlib.sha256(rb).hexdigest(),"instance_streams_exported":len(streams),
      "total_candidate_vertices":total,"vertex_stride_bytes":20,"uv_offset":0,"uv_format":"two uint16 values; scale/signedness unknown","position_offset":8,"color_offset":4,
      "streams":[{k:v for k,v in x.items() if k!="vertices"} for x in streams],"skipped":skipped,
      "limitations":["Only point positions and RGBA-like bytes are exported; no faces/indices are reconstructed.",
       "The 20-byte stride and color/position offsets are sample-derived structural candidates.",
       "The first four bytes are exported as two uint16 UV candidates; scale and signedness remain unconfirmed.",
       "This point cloud is for format investigation, not yet a game-ready mesh."]}
    (out_dir/"vertex_stream_manifest.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
    return report

def main():
    ap=argparse.ArgumentParser(description=__doc__); ap.add_argument("--file-info",type=pathlib.Path,required=True)
    ap.add_argument("--relocations",type=pathlib.Path,required=True); ap.add_argument("--out",type=pathlib.Path,default=pathlib.Path("r4m_vertices"))
    a=ap.parse_args(); r=extract(a.file_info,a.relocations,a.out)
    print(json.dumps({"streams":r["instance_streams_exported"],"candidate_vertices":r["total_candidate_vertices"],"skipped":len(r["skipped"]),"ply":str(a.out/"r4m_scene_points.ply")},indent=2))
if __name__=="__main__": main()
