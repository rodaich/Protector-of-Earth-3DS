#!/usr/bin/env python3
"""Inventory 0x80000008 scene-instance references in the Ben 10 R4M sample.

Each observed special relocation is followed by an offset to a 0x30-byte
instance record. The final word points to a descriptor with a printable name
at +0x10. Candidate coordinate fields are preserved without applying a scale.
"""
from __future__ import annotations
import argparse, csv, hashlib, json, pathlib, struct

def clean_name(data: bytes) -> str:
    raw = data.split(b"\0", 1)[0]
    return raw.decode("ascii", "replace") if raw and all(32 <= x < 127 for x in raw) else ""

def extract(file_info_path: pathlib.Path, relocation_path: pathlib.Path, out_dir: pathlib.Path) -> dict:
    fi = file_info_path.read_bytes()
    rb = relocation_path.read_bytes()
    if len(rb) % 4:
        raise ValueError("relocation stream is not uint32 aligned")
    words = struct.unpack("<" + "I" * (len(rb) // 4), rb)
    instances = []
    for i, value in enumerate(words):
        if value != 0x80000008:
            continue
        if i + 1 >= len(words):
            raise ValueError("truncated 0x80000008 relocation")
        node = words[i + 1]
        if node + 0x30 > len(fi):
            raise ValueError(f"instance node {node:#x} outside file-info")
        row = struct.unpack_from("<12I", fi, node)
        xyz_raw, target = row[8:11], row[11]
        if target + 0x30 > len(fi):
            raise ValueError(f"object descriptor {target:#x} outside file-info")
        name = clean_name(fi[target + 0x10:target + 0x20]) or f"unnamed_{target:06x}"
        obj = struct.unpack_from("<12I", fi, target)
        signed = []
        for raw in xyz_raw:
            low = raw & 0xffff
            signed.append(low - 0x10000 if low & 0x8000 else low)
        sign_extended = all((raw >> 16) == (0xffff if signed[k] < 0 else 0)
                            for k, raw in enumerate(xyz_raw))
        instances.append({
            "relocation_index": i, "instance_offset": node, "object_offset": target,
            "instance_record_words": [f"0x{x:08X}" for x in row],
            "name": name, "position_words": [f"0x{x:08X}" for x in xyz_raw],
            "position_s16_candidate": signed, "position_scale_unknown": True,
            "position_words_sign_extended_s16": sign_extended,
            "object_header_words": [f"0x{x:08X}" for x in obj],
            "object_scalar_f32_candidate": struct.unpack_from("<f", fi, target + 12)[0],
            "object_child_pointer_candidates": [
                {"offset": off, "in_bounds": off < len(fi)} for off in obj[8:11]
            ],
        })
    out_dir.mkdir(parents=True, exist_ok=True)
    counts = {}
    for item in instances:
        counts[item["name"]] = counts.get(item["name"], 0) + 1
    report = {
        "format": "ben10-r4m-scene-instance-inventory-v1",
        "file_info_sha256": hashlib.sha256(fi).hexdigest(),
        "relocations_sha256": hashlib.sha256(rb).hexdigest(),
        "file_info_bytes": len(fi), "instance_record_bytes": 0x30,
        "instance_count": len(instances), "unique_object_names": len(counts),
        "object_name_counts": dict(sorted(counts.items())), "instances": instances,
        "limitations": [
            "0x80000008 is treated as a scene-instance reference based on repeated 0x30-byte records in this sample.",
            "The final word points to a descriptor containing a printable object name.",
            "Three preceding fields look like sign-extended 16-bit coordinates; units, scale and axes remain unknown.",
            "Child pointers are candidates only; mesh vertex/index layouts are not decoded yet."
        ]
    }
    (out_dir / "scene_instances.json").write_text(json.dumps(report, indent=2), encoding="utf-8")
    with (out_dir / "scene_instances.csv").open("w", newline="", encoding="utf-8") as stream:
        fields = ["instance_offset", "object_offset", "name", "x_raw", "y_raw", "z_raw",
                  "x_s16_candidate", "y_s16_candidate", "z_s16_candidate", "object_scalar_f32_candidate"]
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        for item in instances:
            xyz = item["position_s16_candidate"]
            writer.writerow({
                "instance_offset": hex(item["instance_offset"]), "object_offset": hex(item["object_offset"]),
                "name": item["name"], "x_raw": item["position_words"][0],
                "y_raw": item["position_words"][1], "z_raw": item["position_words"][2],
                "x_s16_candidate": xyz[0], "y_s16_candidate": xyz[1], "z_s16_candidate": xyz[2],
                "object_scalar_f32_candidate": item["object_scalar_f32_candidate"]
            })
    return report

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--file-info", type=pathlib.Path, required=True)
    ap.add_argument("--relocations", type=pathlib.Path, required=True)
    ap.add_argument("--out", type=pathlib.Path, default=pathlib.Path("r4m_scene"))
    args = ap.parse_args()
    result = extract(args.file_info, args.relocations, args.out)
    print(json.dumps({"instances": result["instance_count"],
                      "unique_names": result["unique_object_names"],
                      "names": result["object_name_counts"]}, indent=2))

if __name__ == "__main__":
    main()
