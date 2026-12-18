#!/usr/bin/env python3
"""Generic local PSP ISO -> ARM11 AOT homebrew builder.

Requires Python 3.10+, CMake, host C++ compiler, 7-Zip, devkitPro 3ds-dev.
No commercial executable, translated code, ISO or assets are shipped.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import traceback
import tempfile
import time
from psp_incremental import file_hash, write_changed, generate_cached, resources_valid, record_resources, read_marker, marker
from psp_iso_plan import build_plan, write_header, trace_candidates
from psp_resource_pack import build_pack, pack_metadata_plan
from psp_aot_profile import prepare as prepare_hot_units
from psp_codegen_mode import codegen_options, audit_generated
from psp_build_identity import game_title, source_revision, output_name

ROOT = Path(__file__).resolve().parents[1]
BASE = "0x08804000"
BOOT_PATHS = ("PSP_GAME/SYSDIR/BOOT.BIN", "PSP_GAME/SYSDIR/EBOOT.BIN")
MAX_ELF = 64 * 1024 * 1024


def run(*args):
    cmd = [str(a) for a in args]
    print("+", subprocess.list2cmdline(cmd), flush=True)
    subprocess.run(cmd, check=True, stdin=subprocess.DEVNULL)


def elf_valid(data):
    return (52 <= len(data) <= MAX_ELF and data[:7] == b"\x7fELF\x01\x01\x01"
            and struct.unpack_from("<H", data, 18)[0] == 8)


def extract_boot(iso, sevenzip):
    # Extract only a fixed path, never expand an entire disc to the filesystem.
    for name in BOOT_PATHS:
        with subprocess.Popen([sevenzip, "x", "-so", "-y", str(iso), name],
                              stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL) as proc:
            data = proc.stdout.read(MAX_ELF + 1)
            if len(data) > MAX_ELF:
                proc.kill()
                proc.wait()
                raise ValueError("Boot executable exceeds supported limit")
            if proc.wait() == 0 and elf_valid(data):
                return name, data
    raise ValueError("No plaintext ELF32 little-endian MIPS boot executable in ISO; encrypted PRX is not supported")


def find_recompiler(build):
    matches = sorted(p for p in build.rglob("psp_recomp*")
                     if p.is_file() and p.name in ("psp_recomp", "psp_recomp.exe"))
    if len(matches) != 1:
        raise ValueError(f"Expected one psp_recomp executable, found {len(matches)}")
    return matches[0]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iso", type=Path, help="Local PSP ISO containing plaintext boot ELF")
    parser.add_argument("--out", type=Path, default=Path("build/psp-aot-local"))
    parser.add_argument("--devkitpro", default=os.environ.get("DEVKITPRO"))
    parser.add_argument("--7z", dest="sevenzip", default=shutil.which("7z") or shutil.which("7zz"))
    parser.add_argument("--quick-build", action="store_true")
    parser.add_argument("--jobs", type=int, default=min(4, os.cpu_count() or 1))
    parser.add_argument("--software-ge", action="store_true", help="Use EDRAM scanout instead of experimental PICA200 front-end")
    parser.add_argument("--raster-v7", action="store_true", help="Conservative ARM11 row clipping and opaque sprite spans")
    parser.add_argument("--offline-plan-v6", action="store_true", help="Build offline ISO resource plan and enable bounded runtime access trace")
    parser.add_argument("--gpu-first-v5", action="store_true", help="Experimental shared geometry and safe no-effect rejection")
    parser.add_argument("--ge-worker", action="store_true", help="Experimental GE worker requesting New3DS core 2; PICA200 only")
    parser.add_argument("--iso-cache", action="store_true", help="Enable bounded ISO read cache")
    parser.add_argument("--iso-cache-mib", type=int, choices=(2,4,8,16), default=4,
                        help="Maximum lazy cache allocation in MiB (default 4)")
    parser.add_argument("--aot-opt", choices=("size","speed"), default="size",
                        help="AOT optimization experiment: size or speed")
    parser.add_argument("--recompiler", type=Path, help="Use an existing compatible PSPRecomp executable")
    parser.add_argument("--ffmpeg-prefix", type=Path, help="Optional locally built ARM11 static libavcodec prefix for real AVC video")
    parser.add_argument("--keep-transfer-records", action="store_true", help="V37 diagnostic control: retain generated transfer recording calls")
    parser.add_argument("--v40-no-epochs", action="store_true", help="V40 A/B profile without RAM write epochs")
    parser.add_argument("--v41-epochs", action="store_true", help="Experimental V41 texture proof after const mapping audit")
    parser.add_argument("--v41-drop-degenerate", action="store_true", help="Experimental V41 exact degenerate triangles")
    parser.add_argument("--revision", type=int, choices=[*range(7,51),53,54,55], default=7)
    parser.add_argument("--native-texture-capture", type=Path, help="V32 optional local raw GE capture; defaults to native-textures.raw beside ISO")
    parser.add_argument("--native-geometry-capture", type=Path, help="V39 optional local prepared GE capture; defaults to native-geometry.raw beside ISO")
    parser.add_argument("--resource-pack", action="store_true", help="V30 compatibility: use a packed archive rather than loose resources")
    parser.add_argument("--result-file", type=Path, help="Write exact new 3DSX path for Windows GUI")
    parser.add_argument("--v42-fast", action="store_true", help="V42 optional half-resolution and simplified textured model lighting")
    parser.add_argument("--build-mode", choices=("auto","3dsx-only","clean"), default="auto")
    parser.add_argument("--v44-effects", action="store_true", help="Experimental reduced translucent model effects")
    args = parser.parse_args()
    started=time.monotonic()
    if args.v42_fast and args.revision not in (42,43,44,45,46,47,48,49,50,53,54,55): parser.error("--v42-fast requires revision 42 through 50 or 53-55")
    if args.v44_effects and (args.revision not in (44,45,46,47,48,49,50,53,54,55) or not args.v42_fast): parser.error("--v44-effects requires V44 fast")
    if args.native_geometry_capture and args.revision < 39:
        parser.error("--native-geometry-capture requires revision 39")
    if args.v40_no_epochs and args.revision != 40:
        parser.error("--v40-no-epochs requires revision 40")
    if args.revision >= 39 and args.ge_worker:
        parser.error("V39 reserves core 2 for immutable resource read-ahead; use synchronous GPU")
    if args.native_texture_capture and args.revision < 32:
        parser.error("--native-texture-capture requires revision 32 or later")
    if args.offline_plan_v6 and not args.iso_cache:
        parser.error("--offline-plan-v6 requires --iso-cache")
    if args.software_ge and args.gpu_first_v5:
        parser.error("--gpu-first-v5 requires PICA200")
    if args.software_ge and args.ge_worker:
        parser.error("--ge-worker requires PICA200 (omit --software-ge)")
    if (args.v41_epochs or args.v41_drop_degenerate) and args.revision != 41:
        parser.error("V41 experimental flags require revision 41")
    epochs_enabled = (args.revision == 40 and not args.v40_no_epochs) or (args.revision == 41 and args.v41_epochs)
    iso = args.iso.resolve(strict=True)
    out = args.out.resolve()
    if not iso.is_file() or args.jobs < 1:
        parser.error("ISO must be a regular file and jobs must be positive")
    if not args.sevenzip:
        parser.error("7-Zip is required (or supply --7z)")
    if not args.devkitpro:
        parser.error("Set DEVKITPRO or pass --devkitpro")
    dkp = Path(args.devkitpro).resolve()
    toolchain = dkp / "cmake/3DS.cmake"
    if not toolchain.is_file():
        parser.error("devkitPro 3DS.cmake was not found")
    os.environ["DEVKITPRO"] = str(dkp)
    os.environ.setdefault("DEVKITARM", str(dkp / "devkitARM"))
    out.mkdir(parents=True, exist_ok=True)
    print('Extracting boot executable with 7-Zip...', flush=True)
    name, data = extract_boot(iso, args.sevenzip)
    digest = hashlib.sha256(data).hexdigest()
    title=game_title(iso,args.sevenzip)
    commit=source_revision(ROOT)
    version="V41.2" if args.revision==41 else f"V{args.revision}"
    print(f"Game: {title} | build: {version} | source: {commit}",flush=True)
    iso_digest=file_hash(iso)
    work = out / (digest if args.revision<43 else digest+"-"+iso_digest[:12])
    work.mkdir(exist_ok=True)
    elf = work / "boot.elf"
    write_changed(elf,data)
    del data
    if args.recompiler:
        recompiler = args.recompiler.resolve(strict=True)
    else:
        host = out / "host-tools"
        run("cmake", "-S", ROOT, "-B", host, "-DCMAKE_BUILD_TYPE=Release",
            "-DBUILD_TESTING=OFF", "-DBEN10_BUILD_REUSABLE_PSP_HLE=OFF",
            "-DBEN10_BUILD_PSPRECOMP_TESTS=OFF")
        run("cmake", "--build", host, "--config", "Release", "--target",
            "psp_recomp", "--parallel", args.jobs)
        recompiler = find_recompiler(host)
    generated = work / "generated"
    production_options = codegen_options(args.revision, args.keep_transfer_records)
    # Generator identity is the executable, not the entire runtime commit.
    aot_key={"boot":digest,"generator":file_hash(recompiler),"base":BASE,"unit":16384,"options":production_options}
    loose = args.revision >= 30 and not args.resource_pack
    resource = work / ("resources" if loose else "resources.pak") if args.revision >= 8 else None
    def prepare_resources():
        if resource:
            raw_trace = trace_candidates(iso.with_name("iso-read-trace.txt"), iso.stat().st_size, digest) if args.revision >= 24 else None
            resource_key={"iso":iso_digest,"schema":file_hash(ROOT/"tools/psp_resource_pack.py"),"loose":loose,"optimize":args.revision>=18,"deduplicate":args.revision>=19,"trace":sorted((raw_trace or {}).items()) if not loose else []}
            # JSON round-trip normalizes tuple lists for cache equality.
            resource_key=json.loads(json.dumps(resource_key))
            t=time.monotonic()
            resource_hit=args.build_mode!="clean" and resources_valid(work,resource,resource_key,loose)
            if not resource_hit:
                if args.build_mode=="3dsx-only": raise ValueError("No compatible verified resources. Select automatic/full build once.")
                (work/"resources-cache.json").unlink(missing_ok=True)
                print("Packing local resources:", build_pack(iso, resource, optimize=args.revision >= 18, deduplicate=args.revision >= 19, hot_blocks=raw_trace, loose=loose), flush=True)
                record_resources(work,resource,resource_key,loose)
            print(f"Resources cache: {'HIT' if resource_hit else 'MISS'} ({time.monotonic()-t:.1f}s)",flush=True)

    with ThreadPoolExecutor(max_workers=1) as pool:
        pending=pool.submit(prepare_resources) if args.jobs>1 else None
        if pending is None: prepare_resources()
        t=time.monotonic()
        reused=generate_cached(generated,aot_key,lambda stage: run(recompiler,elf,"--auto",stage,BASE,"16384",*production_options),args.build_mode=="clean")
        print(f"AOT cache: {'HIT' if reused else 'MISS'} ({time.monotonic()-t:.1f}s)",flush=True)
        for required in ("generated_registry.cpp", "generated_units.hpp"):
            if not (generated / required).is_file():
                raise ValueError("PSPRecomp did not emit " + required)
        units = sorted(generated.glob("generated_unit_*.cpp"))
        if not units:
            raise ValueError("PSPRecomp emitted zero translation units")
        audit_path=work/"verified-audit-v1.json"
        audit_key=[file_hash(work/"aot-cache.json"),file_hash(ROOT/"tools/psp_codegen_mode.py")]
        saved=read_marker(audit_path) if reused else {}
        codegen_audit=None
        if args.revision>=37:
            if saved.get("key")==audit_key and saved.get("result"):
                codegen_audit=saved["result"]
                print("AOT audit cache HIT",flush=True)
            else:
                codegen_audit=audit_generated(generated,bool(production_options))
                marker(audit_path,dict(key=audit_key,result=codegen_audit))
        if codegen_audit is not None:
            (work / "aot-codegen-summary.json").write_text(json.dumps(codegen_audit,indent=2)+"\n",encoding="utf-8")
            print("AOT production codegen:",codegen_audit,flush=True)
        hot_units = []
        if args.revision >= 24:
            profile_path=iso.with_name("hot-pc-profile.txt")
            if args.revision >= 25:
                from psp_aot_profile import read_profile
                timed_profile=iso.with_name("hot-pc-time-profile.txt")
                if args.revision >= 41 and read_profile(timed_profile,digest):
                    profile_path=timed_profile
                if not read_profile(profile_path,digest):
                    v35_profile=ROOT / "profiles" / (digest + ".v35.txt")
                    profile_path=v35_profile if args.revision >= 35 and read_profile(v35_profile,digest) else ROOT / "profiles" / (digest + ".txt")
            hot_cache=work/"verified-hot-v1.json"
            hot_key=[audit_key,file_hash(profile_path) if profile_path.is_file() else None,file_hash(ROOT/"tools/psp_aot_profile.py"),args.revision]
            hot_file=generated/"generated_aot_hot.cmake"
            previous=read_marker(hot_cache) if reused else {}
            if previous.get("key")==hot_key and hot_file.is_file() and file_hash(hot_file)==previous.get("sha"):
                hot_units=previous["units"]
                print("Hot profile cache HIT",flush=True)
            else:
                hot_units=prepare_hot_units(generated,profile_path,digest,use_spans=args.revision>=25)
                marker(hot_cache,dict(key=hot_key,sha=file_hash(hot_file),units=hot_units))
            print(f"Sampled-PC AOT profile: {len(hot_units)} hot units; source={profile_path.name} (no match = baseline)", flush=True)
        if pending is not None: pending.result()
    native_textures = None
    if args.revision >= 32:
        from psp_native_textures import build_native_pack
        capture = args.native_texture_capture or iso.with_name("native-textures.raw")
        if capture.is_file():
            native_textures = build_native_pack(capture, work / "native-textures.bin")
            print("Offline native texture bank:", native_textures, flush=True)
        elif args.native_texture_capture:
            parser.error("Explicit native texture capture does not exist")
        else:
            print("V32: no local texture capture; original decoder enabled. No native bank claimed.", flush=True)
            # An old output may remain in work; do not advertise it as part of a fresh build.
    native_geometry = None
    if args.revision >= 39:
        from psp_native_geometry import build_geometry_pack
        capture = args.native_geometry_capture or iso.with_name("native-geometry.raw")
        if capture.is_file():
            native_geometry = build_geometry_pack(capture, work / "native-geometry.bin", digest)
            print("Offline native geometry bank:", native_geometry, flush=True)
        elif args.native_geometry_capture:
            parser.error("Explicit native geometry capture does not exist")
        else:
            print("V39: no local geometry capture; original vertex decoder enabled.", flush=True)
    plan_blocks, plan_source = [], "disabled"
    if args.offline_plan_v6:
        try:
            if loose:
                plan_source="loose-resource-directory"
            elif resource:
                scores=trace_candidates(iso.with_name("iso-read-trace.txt"), resource.stat().st_size, digest)
                plan_blocks=sorted(b for b,_ in scores.most_common(16))
                plan_source="pack-trace" if plan_blocks else "empty"
                if args.revision >= 18 and not plan_blocks:
                    plan_blocks=pack_metadata_plan(resource)
                    plan_source="pack-metadata" if plan_blocks else "empty"
            else:
                plan_blocks, plan_source = build_plan(iso, digest)
        except (OSError, ValueError, struct.error):
            plan_source = "empty"
        write_header(generated / "generated_iso_plan.hpp", plan_blocks, (iso if loose else (resource or iso)).stat().st_size)
        print(f"Offline ISO plan: {len(plan_blocks)} blocks ({plan_source}), no asset copies", flush=True)
    profile = ("software" if args.software_ge else "pica200")
    if args.ge_worker:
        profile += "-worker"
    if args.iso_cache:
        profile += "-cache"
    if args.iso_cache and args.iso_cache_mib != 4:
        profile += "-mib" + str(args.iso_cache_mib)
    if args.aot_opt != "size":
        profile += "-o2"
    if args.gpu_first_v5:
        profile += "-v5"
    if args.offline_plan_v6:
        profile += "-v6"
    if args.raster_v7:
        profile += "-v7"
    if args.revision >= 8:
        profile += "-r" + str(args.revision)
    if args.v40_no_epochs:
        profile += "-no-epochs"
    if args.v41_epochs:
        profile += "-epochs"
    if args.v41_drop_degenerate:
        profile += "-degenerate"
    if args.v42_fast:
        profile += "-fast"
    if args.v44_effects:
        profile += "-effects"
    if args.revision >= 37 and args.keep_transfer_records:
        profile += "-transfer-debug"
    if args.revision >= 30 and args.resource_pack:
        profile += "-packed"
    arm_cmake = os.environ.get("PSP_ARM_CMAKE_WRAPPER")
    def run_arm(*args):
        if arm_cmake:
            run(os.environ["PSP_MSYS_BASH"], arm_cmake, *args)
        else:
            run("cmake", *args)
    build_variant = profile + "-mib" + str(args.iso_cache_mib if args.iso_cache else 0) + "-" + args.aot_opt
    if args.quick_build: build_variant+="-quick1"
    if arm_cmake:
        # Windows-native GNU binutils can fail on long absolute object paths.
        # Keep the ARM build tree short, independent of the long ISO hash path.
        cache_key = hashlib.sha256((str(ROOT) + "|" + digest + "|" + build_variant + "|" + str(dkp) + "|" + file_hash(toolchain) + "|" + file_hash(dkp/"devkitARM/bin"/("arm-none-eabi-gcc.exe" if os.name=="nt" else "arm-none-eabi-gcc"))).encode("utf-8")).hexdigest()[:20]
        arm = Path(tempfile.gettempdir()) / "pspr-arm" / cache_key
        print("Short ARM11 build directory:", arm, flush=True)
    else:
        arm = work / ("arm-" + build_variant)
    if args.build_mode=="clean" and arm.exists(): shutil.rmtree(arm)
    arm_start=time.monotonic()
    configure_args=("-S", ROOT / "platform/3ds-ben10", "-B", arm,
        "-DCMAKE_TOOLCHAIN_FILE=" + str(toolchain), "-DCMAKE_BUILD_TYPE=Release",
        "-DPSP_BUILD_GENERIC_ISO_LAUNCHER=ON", "-DPSP_GENERIC_AOT=ON",
        "-DPSP_GENERIC_AOT_PICA200=" + ("OFF" if args.software_ge else "ON"),
        "-DPSP_NEW3DS_GE_WORKER=" + ("ON" if args.ge_worker else "OFF"),
        "-DPSP_ISO_CACHE=" + ("ON" if args.iso_cache else "OFF"),
        "-DPSP_ISO_CACHE_MIB=" + str(args.iso_cache_mib),
        "-DBEN10_AOT_OPT=" + ("-O2 -fno-gcse -fno-schedule-insns -fno-schedule-insns2" if args.aot_opt == "speed" else "-Os -fno-gcse -fno-schedule-insns -fno-schedule-insns2"),
        "-DPSP_FAST_GRAPHICS=ON",
        "-DPSP_NATIVE_V19=" + ("ON" if args.revision >= 19 else "OFF"),
        "-DPSP_V40_NO_EPOCHS=" + ("ON" if not epochs_enabled else "OFF"),
        "-DPSP_BUILD_VERSION=" + version, "-DPSP_BUILD_COMMIT=" + commit,
        "-DPSP_GE_V55=" + ("ON" if args.revision == 55 else "OFF"),
        "-DPSP_GE_V54=" + ("ON" if args.revision >= 54 else "OFF"),
        "-DPSP_GE_V53=" + ("ON" if args.revision >= 53 else "OFF"),
        "-DPSP_GE_V50=" + ("ON" if args.revision >= 50 else "OFF"),
        "-DPSP_GE_V49=" + ("ON" if args.revision >= 49 else "OFF"),
        "-DPSP_GE_V48=" + ("ON" if args.revision >= 48 else "OFF"),
        "-DPSP_GE_V47=" + ("ON" if args.revision >= 47 else "OFF"),
        "-DPSP_GE_V46=" + ("ON" if args.revision >= 46 else "OFF"),
        "-DPSP_GE_V45=" + ("ON" if args.revision >= 45 else "OFF"),
        "-DPSP_GE_V44=" + ("ON" if args.revision >= 44 else "OFF"),
        "-DPSP_V44_EFFECTS=" + ("ON" if args.v44_effects else "OFF"),
        "-DPSP_GE_V43=" + ("ON" if args.revision >= 43 else "OFF"),
        "-DPSP_GE_V42=" + ("ON" if args.revision >= 42 else "OFF"),
        "-DPSP_V42_FAST=" + ("ON" if args.v42_fast else "OFF"),
        "-DPSP_GE_V41=" + ("ON" if args.revision >= 41 else "OFF"),
        "-DPSP_V41_EXPERIMENT_EPOCHS=" + ("ON" if args.v41_epochs else "OFF"),
        "-DPSP_V41_DROP_DEGENERATE=" + ("ON" if args.v41_drop_degenerate else "OFF"),
        "-DPSP_GE_V40=" + ("ON" if args.revision >= 40 else "OFF"),
        "-DPSP_GE_V39=" + ("ON" if args.revision >= 39 else "OFF"),
        "-DPSP_GE_V38=" + ("ON" if args.revision >= 38 else "OFF"),
        "-DPSP_GE_V36=" + ("ON" if args.revision >= 36 else "OFF"),
        "-DPSP_GE_V35=" + ("ON" if args.revision >= 35 else "OFF"),
        "-DPSP_GE_V34=" + ("ON" if args.revision >= 34 else "OFF"),
        "-DPSP_GE_V33=" + ("ON" if args.revision >= 33 else "OFF"),
        "-DPSP_GE_V32=" + ("ON" if args.revision >= 32 else "OFF"),
        "-DPSP_GE_V31=" + ("ON" if args.revision >= 31 else "OFF"),
        "-DPSP_GE_V30=" + ("ON" if args.revision >= 30 else "OFF"),
        "-DPSP_GE_V29=" + ("ON" if args.revision >= 29 else "OFF"),
        "-DPSP_GE_V28=" + ("ON" if args.revision >= 28 else "OFF"),
        "-DPSP_GE_V27=" + ("ON" if args.revision >= 27 else "OFF"),
        "-DPSP_GE_V26=" + ("ON" if args.revision >= 26 else "OFF"),
        "-DPSP_GE_V25=" + ("ON" if args.revision >= 25 else "OFF"),
        "-DPSP_GE_V24=" + ("ON" if args.revision >= 24 else "OFF"),
        "-DPSP_GE_V23=" + ("ON" if args.revision >= 23 else "OFF"),
        "-DPSP_GE_V22=" + ("ON" if args.revision >= 22 else "OFF"),
        "-DPSP_GE_V20=" + ("ON" if args.revision >= 20 else "OFF"),
        "-DPSP_GE_V18=" + ("ON" if args.revision >= 18 else "OFF"),
        "-DPSP_VFPU_V13=" + ("ON" if args.revision >= 13 else "OFF"),
        "-DPSP_GE_V14=" + ("ON" if args.revision >= 14 else "OFF"),
        "-DPSP_MEDIA_V15=" + ("ON" if args.revision >= 15 else "OFF"),
        "-DPSP_NATIVE_LTO_V16=" + ("ON" if args.revision >= 16 else "OFF"),
        "-DPSP_RESOURCE_PACK_V8=" + ("ON" if args.revision >= 8 else "OFF"),
        "-DPSP_TEXTURE_V9=" + ("ON" if args.revision >= 9 else "OFF"),
        "-DPSP_NATIVE_OPT_V10=" + ("ON" if args.revision >= 10 else "OFF"),
        "-DPSP_CACHE_V11=" + ("ON" if args.revision >= 11 else "OFF"),
        "-DPSP_RASTER_V7=" + ("ON" if args.raster_v7 else "OFF"),
        "-DPSP_ISO_PLAN_V6=" + ("ON" if args.offline_plan_v6 else "OFF"),
        "-DPSP_GPU_FIRST_V5=" + ("ON" if args.gpu_first_v5 else "OFF"),
        "-DBEN10_AOT_DIR=" + str(generated), "-DBEN10_EXPECTED_BOOT_SHA256=" + digest,
        "-DBEN10_LOAD_BASE=" + BASE,
        "-DPSP_FFMPEG_PREFIX=" + (str(args.ffmpeg_prefix.resolve(strict=True)) if args.ffmpeg_prefix else ""))
    if args.quick_build:
        configure_args+=("-DPSP_QUICK_BUILD=ON","-DPSP_NATIVE_LTO_V16=OFF","-DBEN10_AOT_OPT=-O1 -fno-gcse -fno-schedule-insns -fno-schedule-insns2")
    config_marker=arm/"pspr-config.json"
    configure_key=[str(x) for x in configure_args]
    if (arm/"CMakeCache.txt").is_file() and read_marker(config_marker).get("args")==configure_key:
        print("ARM CMake configuration cache HIT; Ninja checks source dependencies.",flush=True)
    else:
        config_marker.unlink(missing_ok=True)
        run_arm(*configure_args)
        marker(config_marker,{"args":configure_key})
    run_arm("--build", arm, "--target", "psp_iso_launcher_3dsx", "--parallel", args.jobs)
    print(f"ARM compile/link: {time.monotonic()-arm_start:.1f}s; total: {time.monotonic()-started:.1f}s",flush=True)
    executable = arm / "psp-iso-launcher.3dsx"
    if not executable.is_file() or not executable.stat().st_size:
        raise ValueError("No valid 3DSX produced")
    variant="turbo" if args.v44_effects else "fast" if args.v42_fast else ("software" if args.software_ge else ("epochs" if args.v41_epochs else ("degenerate" if args.v41_drop_degenerate else "normal")))
    if args.quick_build: variant+="-quick"
    output = work / (output_name(title,version,variant,commit) if args.result_file or args.revision>=42 else ("psp-aot-" + profile + ".3dsx"))
    shutil.copy2(executable, output)
    manifest = {"quick_build":args.quick_build,"game_title":title,"build_version":version,"source_commit":commit,"v42_fast":args.v42_fast,"v44_effects":args.v44_effects,"boot_path": name, "boot_sha256": digest, "load_base": BASE,
                "aot_translation_units": len(units), "aot_codegen": codegen_audit, "graphics": "software" if args.software_ge else "PICA200",
                "ge_worker_requested": args.ge_worker, "iso_cache": args.iso_cache,
                "iso_cache_mib": args.iso_cache_mib if args.iso_cache else 0,
                "aot_opt": args.aot_opt, "resource_pack": resource.name if resource and not loose else None, "resource_directory": resource.name if loose else None, "performance_revision": args.revision, "v40_memory_epochs": epochs_enabled, "v41_degenerate": args.v41_drop_degenerate, "hot_profile_source": profile_path.name if args.revision >= 24 else None, "hot_aot_units": hot_units, "scheduled_hot_units": hot_units[:8] if args.revision >= 40 else (hot_units[:4] if args.revision >= 39 else []), "raster_v7": args.raster_v7, "offline_plan_v6": args.offline_plan_v6,
                "iso_plan_blocks": len(plan_blocks), "iso_plan_source": plan_source, "gpu_first_v5": args.gpu_first_v5,
                "avc_decoder": bool(args.ffmpeg_prefix), "native_textures": native_textures, "native_geometry": native_geometry, "core2_read_ahead": args.revision >= 39 and loose,
                "3dsx_sha256": hashlib.sha256(output.read_bytes()).hexdigest(),
                "3dsx": output.name, "iso_sd_directory": "/3ds/psp-iso/"}
    output.with_suffix(".json").write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    if args.result_file:
        result=args.result_file.resolve()
        result.parent.mkdir(parents=True,exist_ok=True)
        write_changed(result,str(output.resolve())+"\n")
    print("Build complete:", output)
    print("Copy resources/ and resources.index (no ISO required) to SD:/3ds/psp-iso/." if loose else "Copy resources.pak (no ISO required) to SD:/3ds/psp-iso/." if resource else "Copy the original ISO to SD:/3ds/psp-iso/.")
    if native_textures:
        print("Copy native-textures.bin to SD:/3ds/psp-iso/ (optional local cache).")
    if native_geometry:
        print("Copy native-geometry.bin to SD:/3ds/psp-iso/ (optional local cache).")
    print("Compilation is not a proof of game compatibility; validate on Azahar or hardware.")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        traceback.print_exc()
        print("Build failed:", exc, file=sys.stderr)
        sys.exit(1)
