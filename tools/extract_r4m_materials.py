#!/usr/bin/env python3
"""Map R4M scene instances to their material records and indexed textures.

The sample's object descriptor points to a mesh header at object+0x20. The
first word of that mesh header points to a 32-byte material record; word +0x08
of the material record points to a texture record. This is emitted as a
sample-derived cross-reference, preserving raw fields and unresolved links.
"""
from __future__ import annotations
import argparse,hashlib,json,pathlib,struct

TEXTURE_MAGIC=0x00623800

def extract(fi_path:pathlib.Path,rel_path:pathlib.Path,out_dir:pathlib.Path)->dict:
    fi=fi_path.read_bytes(); rb=rel_path.read_bytes()
    if len(rb)%4: raise ValueError("relocation stream is not uint32 aligned")
    words=struct.unpack("<"+"I"*(len(rb)//4),rb)
    texture_offsets={words[i+1] for i,x in enumerate(words) if x==0x80000001 and i+1<len(words)}
    rows=[]; materials={}
    for i,x in enumerate(words):
        if x!=0x80000008: continue
        if i+1>=len(words): continue
        node=words[i+1]
        if node+0x30>len(fi): continue
        obj=struct.unpack_from("<12I",fi,node)[11]
        if obj+0x30>len(fi): continue
        name=fi[obj+0x10:obj+0x20].split(b"\0",1)[0].decode("ascii","replace")
        mesh=struct.unpack_from("<I",fi,obj+0x20)[0]
        if mesh+4>len(fi): continue
        material=struct.unpack_from("<I",fi,mesh)[0]
        if material+32>len(fi):
            rows.append({"name":name,"instance_offset":node,"object_offset":obj,"mesh_header_offset":mesh,"material_offset":material,"status":"material pointer out of bounds"})
            continue
        fields=struct.unpack_from("<8I",fi,material)
        material_target=fields[2]
        texture=material_target
        wrapper_offset=None
        is_texture=False
        width=height=storage=None
        if texture in texture_offsets and texture+0x30<=len(fi):
            magic,width,height,_,_,_,storage,_,_=struct.unpack_from("<9I",fi,texture)
            is_texture=(magic==TEXTURE_MAGIC)
        elif material_target+0x34<=len(fi):
            wrapper_magic=struct.unpack_from("<I",fi,material_target)[0]
            if wrapper_magic==0x0062387C:
                wrapper_offset=material_target
                candidate=struct.unpack_from("<I",fi,material_target+0x30)[0]
                if candidate in texture_offsets and candidate+0x30<=len(fi):
                    magic,width,height,_,_,_,storage,_,_=struct.unpack_from("<9I",fi,candidate)
                    if magic==TEXTURE_MAGIC:
                        texture=candidate
                        is_texture=True
        row={"name":name,"instance_offset":node,"object_offset":obj,"mesh_header_offset":mesh,
             "material_offset":material,"material_words":[f"0x{v:08X}" for v in fields],
             "material_target":material_target,"texture_wrapper_offset":wrapper_offset,
             "texture_offset":texture if is_texture else None,"texture_linked":is_texture,
             "texture_width":width if is_texture else None,"texture_height":height if is_texture else None,
             "texture_storage_code":storage if is_texture else None,
             "status":"linked through texture wrapper" if is_texture and wrapper_offset is not None else "linked to R4M texture relocation" if is_texture else "unresolved/non-texture material target"}
        rows.append(row)
        materials.setdefault(material,{"material_target":material_target,"texture_wrapper_offset":wrapper_offset,
            "texture_offset":texture if is_texture else None,"texture_linked":is_texture,"object_names":[],"instance_count":0})
        materials[material]["instance_count"]+=1
        materials[material]["object_names"].append(name)
    out_dir.mkdir(parents=True,exist_ok=True)
    linked=sum(1 for r in rows if r.get("texture_linked"))
    report={"format":"ben10-r4m-material-texture-map-v1","file_info_sha256":hashlib.sha256(fi).hexdigest(),
      "relocations_sha256":hashlib.sha256(rb).hexdigest(),"instance_count":len(rows),
      "linked_instance_count":linked,"unresolved_instance_count":len(rows)-linked,
      "unique_material_count":len(materials),"unique_linked_texture_count":len({r["texture_offset"] for r in rows if r.get("texture_linked")}),
      "materials":{f"0x{k:08X}":v for k,v in sorted(materials.items())},"instances":rows,
      "limitations":["Material +0x08 is treated as a texture-record pointer because it matches texture relocation targets in this sample.",
       "Other material fields are preserved raw; shader, blending, UV transforms and render-state semantics are not decoded."]}
    (out_dir/"material_texture_map.json").write_text(json.dumps(report,indent=2),encoding="utf-8")
    with (out_dir/"material_texture_map.csv").open("w",newline="",encoding="utf-8") as f:
        import csv
        fields=["name","instance_offset","object_offset","material_offset","texture_offset","texture_linked","texture_width","texture_height","texture_storage_code","status"]
        w=csv.DictWriter(f,fieldnames=fields); w.writeheader()
        for r in rows: w.writerow({k:r.get(k) for k in fields})
    return report

def main():
    ap=argparse.ArgumentParser(description=__doc__); ap.add_argument("--file-info",type=pathlib.Path,required=True)
    ap.add_argument("--relocations",type=pathlib.Path,required=True); ap.add_argument("--out",type=pathlib.Path,default=pathlib.Path("r4m_materials"))
    a=ap.parse_args(); r=extract(a.file_info,a.relocations,a.out)
    print(json.dumps({k:r[k] for k in ("instance_count","linked_instance_count","unresolved_instance_count","unique_material_count","unique_linked_texture_count")},indent=2))
if __name__=="__main__": main()
