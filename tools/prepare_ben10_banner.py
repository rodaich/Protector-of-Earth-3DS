#!/usr/bin/env python3
"""Prepare a real 3DS Extended Banner: HOME Menu-rotatable CGFX model + game audio."""
from __future__ import annotations
import argparse, json, shutil, subprocess, sys
from pathlib import Path

def run(cmd):
    print("+", " ".join(map(str, cmd)), flush=True)
    subprocess.run(list(map(str, cmd)), check=True)

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--game-dir", type=Path, required=True)
    p.add_argument("--out-dir", type=Path, required=True)
    p.add_argument("--pycgfx", type=Path, required=True)
    a = p.parse_args()
    a.out_dir.mkdir(parents=True, exist_ok=True)
    try:
        import numpy as np
        import trimesh
    except ImportError as e:
        raise SystemExit(f"Missing banner model dependency: {e}")

    # A low-poly, fully 3D Omnitrix-inspired medallion. The HOME Menu rotates
    # the static 3D model automatically when the title is selected.
    scene = trimesh.Scene(base_frame="COMMON")
    def add(name, mesh, color):
        mesh.visual.face_colors = color
        scene.add_geometry(mesh, geom_name=name, node_name=name)
    outer = trimesh.creation.torus(major_radius=0.76, minor_radius=0.12, major_sections=48, minor_sections=12)
    add("OmnitrixOuterRing", outer, [82, 226, 55, 255])
    base = trimesh.creation.cylinder(radius=0.66, height=0.16, sections=48)
    base.apply_translation([0, 0, 0.0])
    add("GraphiteHousing", base, [18, 25, 30, 255])
    face = trimesh.creation.cylinder(radius=0.53, height=0.18, sections=48)
    face.apply_translation([0, 0, 0.11])
    add("GreenDial", face, [26, 150, 48, 255])
    inner = trimesh.creation.torus(major_radius=0.48, minor_radius=0.035, major_sections=48, minor_sections=8)
    inner.apply_translation([0, 0, 0.22])
    add("DialBezel", inner, [180, 245, 120, 255])
    # Four beveled markers make the front recognizable from a distance.
    for i, angle in enumerate((0, 90, 180, 270)):
        marker = trimesh.creation.box(extents=[0.08, 0.22, 0.035])
        marker.apply_transform(trimesh.transformations.rotation_matrix(np.deg2rad(angle), [0,0,1]))
        marker.apply_translation([0, 0.0, 0.235])
        add(f"Marker{i}", marker, [225, 255, 225, 255])
    glb = a.out_dir / "ben10-omnitrix-3d.glb"
    glb.write_bytes(scene.export(file_type="glb"))
    cgfx = a.out_dir / "ben10-banner.cgfx"
    run([sys.executable, a.pycgfx, glb, "--output", cgfx]) if False else run([sys.executable, a.pycgfx, glb])
    generated = glb.with_suffix(".cgfx")
    if generated.exists() and generated != cgfx:
        shutil.move(generated, cgfx)
    if not cgfx.is_file():
        raise SystemExit("pycgfx did not create the expected CGFX banner model")
    if cgfx.stat().st_size >= 512 * 1024:
        raise SystemExit(f"CGFX exceeds 512 KiB 3DS HOME Menu limit: {cgfx.stat().st_size}")

    # Prefer music/BGM assets from the user's own ISO. Never silently substitute
    # silence: if no decodable music is present, fail and report the missing asset.
    candidates = []
    exts = {".at3", ".oma", ".wav", ".mp3", ".ogg", ".flac", ".adx", ".aix", ".m4a"}
    for f in a.game_dir.rglob("*"):
        if f.is_file() and f.suffix.lower() in exts:
            low = str(f).lower()
            score = sum(k in low for k in ("bgm", "music", "title", "menu", "opening", "theme"))
            candidates.append((-score, f))
    candidates.sort(key=lambda x: (x[0], str(x[1]).lower()))
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        raise SystemExit("ffmpeg is required to decode the soundtrack extracted from the user ISO")
    wav = a.out_dir / "ben10-banner-music.wav"
    selected = None
    errors = []
    for _, source in candidates:
        try:
            run([ffmpeg, "-y", "-v", "error", "-i", source, "-t", "0.5",
                 "-ac", "1", "-ar", "11025", "-sample_fmt", "s16",
                 "-c:a", "pcm_s16le", wav])
            if wav.is_file() and wav.stat().st_size > 10000:
                selected = source
                break
        except subprocess.CalledProcessError:
            errors.append(str(source))
    if selected is None:
        raise SystemExit("No decodable game music track found in the ISO; searched "
                         + str(len(candidates)) + " candidate audio files. Refusing to package silence.")
    report = {
        "banner_type": "3D CGFX Extended Banner",
        "home_menu_rotation": "native HOME Menu 3D model rotation",
        "model": str(glb.name),
        "cgfx": str(cgfx.name),
        "cgfx_bytes": cgfx.stat().st_size,
        "audio_source_in_user_iso": str(selected.relative_to(a.game_dir)),
        "audio_output": wav.name,
        "audio_bytes": wav.stat().st_size,
        "audio_duration_limit_seconds": 0.5,
        "audio_format": "PCM WAV, mono, 11025 Hz, 16-bit (compact HOME Menu banner audio)",
        "failed_audio_candidates": errors[:20],
    }
    (a.out_dir / "banner-source-report.json").write_text(json.dumps(report, indent=2) + "\n")
    print(json.dumps(report, indent=2))

if __name__ == "__main__":
    main()
