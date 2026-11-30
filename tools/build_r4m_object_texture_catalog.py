#!/usr/bin/env python3
"""Build a visual cross-reference from R4M scene objects to source/PICA textures.

The report preserves ambiguity: it links only the pointers already observed by
extract_r4m_materials.py and never guesses which material is the player.
"""
from __future__ import annotations

import argparse
import html
import json
import os
from pathlib import Path


def build(materials_path: Path, textures_path: Path, pica_path: Path,
          output_dir: Path) -> dict:
    materials = json.loads(materials_path.read_text(encoding="utf-8"))
    textures = json.loads(textures_path.read_text(encoding="utf-8"))
    pica = json.loads(pica_path.read_text(encoding="utf-8"))
    texture_by_offset = {
        int(item["record_offset"]): item for item in textures.get("textures", [])
        if isinstance(item.get("record_offset"), int)
    }
    pica_by_source = {
        item["source_png"]: item["output"] for item in pica.get("textures", [])
        if isinstance(item.get("source_png"), str) and isinstance(item.get("output"), str)
    }

    grouped = {}
    unresolved = []
    for instance in materials.get("instances", []):
        name = str(instance.get("name") or "unnamed")
        texture_offset = instance.get("texture_offset")
        if not instance.get("texture_linked") or not isinstance(texture_offset, int):
            unresolved.append({
                "object_name": name,
                "material_offset": instance.get("material_offset"),
                "status": instance.get("status", "unresolved"),
            })
            continue
        texture = texture_by_offset.get(texture_offset)
        if texture is None:
            unresolved.append({
                "object_name": name,
                "material_offset": instance.get("material_offset"),
                "texture_offset": texture_offset,
                "status": "linked texture pointer absent from texture manifest",
            })
            continue
        key = (instance.get("material_offset"), texture_offset)
        row = grouped.setdefault(key, {
            "material_offset": instance.get("material_offset"),
            "texture_offset": texture_offset,
            "texture_index": texture.get("index"),
            "width": texture.get("width"),
            "height": texture.get("height"),
            "format": texture.get("format"),
            "object_names": [],
            "instance_count": 0,
            "source_variants": [],
        })
        row["instance_count"] += 1
        if name not in row["object_names"]:
            row["object_names"].append(name)
        for variant in texture.get("variants", []):
            png = variant.get("png")
            if not isinstance(png, str):
                continue
            item = {
                "png": png,
                "layout": variant.get("layout"),
                "nibble_low_first": variant.get("nibble_low_first"),
                "pica_texture": pica_by_source.get(png),
            }
            if item not in row["source_variants"]:
                row["source_variants"].append(item)

    rows = sorted(grouped.values(), key=lambda item: (
        item["texture_index"] if isinstance(item["texture_index"], int) else 999999,
        str(item["material_offset"]),
    ))
    output_dir.mkdir(parents=True, exist_ok=True)
    report = {
        "format": "r4m-object-material-texture-catalog-v1",
        "source_material_report": materials_path.name,
        "source_texture_manifest": textures_path.name,
        "pica_texture_manifest": pica_path.name,
        "linked_material_texture_pairs": len(rows),
        "linked_scene_instances": sum(row["instance_count"] for row in rows),
        "unresolved_instances": unresolved,
        "entries": rows,
        "limitations": [
            "Object/material links are based on the sample-derived pointers in material_texture_map.json.",
            "A linked texture is not proof that its palette, swizzle, UVs, transparency or render state are visually correct.",
            "No object is automatically labelled as the player; names and references are shown as extracted.",
        ],
    }
    (output_dir / "r4m_object_texture_catalog.json").write_text(
        json.dumps(report, indent=2, ensure_ascii=False), encoding="utf-8")

    cols, card_w, card_h, gap = 3, 300, 250, 18
    rows_count = max(1, (len(rows) + cols - 1) // cols)
    width = cols * card_w + (cols + 1) * gap
    height = rows_count * card_h + (rows_count + 1) * gap
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="{width}" height="{height}" viewBox="0 0 {width} {height}">',
        '<rect width="100%" height="100%" fill="#20242b"/>',
    ]
    for index, entry in enumerate(rows):
        x = gap + (index % cols) * (card_w + gap)
        y = gap + (index // cols) * (card_h + gap)
        parts.append(f'<rect x="{x}" y="{y}" width="{card_w}" height="{card_h}" rx="10" fill="#303640" stroke="#596273"/>')
        parts.append(f'<text x="{x+12}" y="{y+22}" fill="#ffffff" font-family="sans-serif" font-size="14" font-weight="bold">Texture {entry["texture_index"]} | {entry["width"]}x{entry["height"]}</text>')
        variants = entry["source_variants"]
        if variants:
            png = variants[0]["png"]
            image_path = os.path.relpath(textures_path.parent / png, output_dir).replace(os.sep, "/")
            parts.append(f'<image x="{x+12}" y="{y+32}" width="128" height="128" preserveAspectRatio="xMidYMid meet" xlink:href="{html.escape(image_path, quote=True)}"/>')
            parts.append(f'<text x="{x+150}" y="{y+52}" fill="#d9e0ea" font-family="sans-serif" font-size="11">{html.escape(str(entry["format"] or "unknown"))}</text>')
            parts.append(f'<text x="{x+150}" y="{y+72}" fill="#d9e0ea" font-family="sans-serif" font-size="11">Variants: {len(variants)}</text>')
            pica_count = sum(1 for variant in variants if variant.get("pica_texture"))
            parts.append(f'<text x="{x+150}" y="{y+92}" fill="#d9e0ea" font-family="sans-serif" font-size="11">PICA exports: {pica_count}</text>')
        else:
            parts.append(f'<text x="{x+12}" y="{y+60}" fill="#ffcc80" font-family="sans-serif" font-size="12">No preview variant</text>')
        names = ", ".join(entry["object_names"])
        if len(names) > 74:
            names = names[:71] + "..."
        parts.append(f'<text x="{x+12}" y="{y+180}" fill="#ffffff" font-family="sans-serif" font-size="12">Instances: {entry["instance_count"]} | Material: {entry["material_offset"]}</text>')
        parts.append(f'<text x="{x+12}" y="{y+202}" fill="#c5cedb" font-family="sans-serif" font-size="11">{html.escape(names)}</text>')
        pica_names = [v["pica_texture"] for v in variants if v.get("pica_texture")]
        pica_label = ", ".join(pica_names[:2]) or "not exported"
        parts.append(f'<text x="{x+12}" y="{y+224}" fill="#9fb4d0" font-family="monospace" font-size="10">{html.escape(pica_label[:46])}</text>')
    parts.append("</svg>")
    (output_dir / "r4m_object_texture_catalog.svg").write_text(
        "\n".join(parts), encoding="utf-8")
    report["preview"] = "r4m_object_texture_catalog.svg"
    return report


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--materials", type=Path, required=True)
    parser.add_argument("--textures", type=Path, required=True)
    parser.add_argument("--pica", type=Path, required=True)
    parser.add_argument("--out", type=Path, default=Path("r4m_texture_catalog"))
    args = parser.parse_args()
    report = build(args.materials, args.textures, args.pica, args.out)
    print(json.dumps({
        "linked_material_texture_pairs": report["linked_material_texture_pairs"],
        "linked_scene_instances": report["linked_scene_instances"],
        "unresolved_instances": len(report["unresolved_instances"]),
        "preview": str(args.out / report["preview"]),
    }, indent=2, ensure_ascii=False))


if __name__ == "__main__":
    main()
