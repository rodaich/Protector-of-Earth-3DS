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
from psp_cmake_generator import generator_args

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
    parser.add_argument("--keep-transfer-records", action="store_true", help="Diagnostic control: retain generated transfer and memory PC traces")
    parser.add_argument("--v62-reference", action="store_true", help="A/B reference: keep V62 memory-PC checks rather than V63 full release emission")
    parser.add_argument("--v64-parallel-pack", action="store_true", help="Experimental core-2 vertex packing; compare with V63 under the same replay")
    parser.add_argument("--v66-matrix-ct", action="store_true", help="Experimental compile-time VFPU matrix lane mapping")
    parser.add_argument("--v82-aot-schedule", action="store_true", help="Enable instruction scheduling for all native AOT units; combine with size for compact cold code")
    parser.add_argument("--v81-extended-heap", action="store_true", help="Use larger bounded heap when the process actually has memory headroom")
    parser.add_argument("--new3ds-cia", action="store_true", help="Also package private native Ben 10 CIA using reviewed New 3DS permissions")
    parser.add_argument("--makerom", type=Path, help="Verified Project_CTR makerom executable for CIA")
    parser.add_argument("--v83-ge-state", action="store_true", help="Exact native GE signature, material and lighting state fast paths")
    parser.add_argument("--v84-pack-indices", action="store_true", help="Exact packed native triangle indices")
    parser.add_argument("--v101-index-cache", action="store_true", help="Optional cached exact sequential triangle-list indices")
    parser.add_argument("--v171-vm-census", action="store_true", help="Private original VM combat census (diagnostic only)")
    parser.add_argument("--v129-snapshot-overlap", action="store_true", help="Experimental original-only immutable GE worker, allowing complete jobs to overlap guest execution")
    parser.add_argument("--v126-framebuffer-authority", action="store_true", help="Optional proven GPU-current target snapshot omission; requires V129")
    parser.add_argument("--v133-full-session", action="store_true", help="Optional authenticated worker beyond deterministic replay window; requires V129")
    parser.add_argument("--v130-native-leaf", action="store_true", help="Optional exact original hot leaf native chain specialization")
    parser.add_argument("--v103-direct-triangles", action="store_true", help="Optional exact contiguous independent triangle DrawArrays submission")
    parser.add_argument("--v105-direct-profile", action="store_true", help="Diagnostic include successful inline direct AOT chains in V97")
    parser.add_argument("--v96-compare64", action="store_true", help="Experimental exact large texture/geometry compare on ARM11")
    parser.add_argument("--v95-ge-hazard", action="store_true", help="Diagnostic owner-thread GE memory page conflict census")
    parser.add_argument("--v97-chain-profile", action="store_true", help="Diagnostic late-combat original AOT chain call sampling")
    parser.add_argument("--v94-quiet-gpu-timing", action="store_true", help="Disable observational GPU renderer timing, retain real frame counters")
    parser.add_argument("--v93-group-fpu", action="store_true", help="Also group original FPR bit-cast memory words with GPR words")
    parser.add_argument("--v91-group-words", action="store_true", help="Group proven consecutive original AOT word loads/stores")
    parser.add_argument("--v90-material-batch", action="store_true", help="Merge exact effective fragment state model draws")
    parser.add_argument("--v88-ge-window", action="store_true", help="Measure GE list overlap/callback windows without changing execution")
    parser.add_argument("--v87-clut-token", action="store_true", help="Exact unchanged palette reuse without redundant GE invalidation")
    parser.add_argument("--v86-copy-loop", action="store_true", help="Verified original large two-word copy loop native fast path")
    parser.add_argument("--v162-wide-units", action="store_true", help="Experimental 32 KiB native AOT units, retaining every legacy dispatcher entry")
    parser.add_argument("--v85-small-units", action="store_true", help="Generate exact native AOT in smaller 8 KiB guest ranges")
    parser.add_argument("--v78-ge-plain", action="store_true", help="Exact GE plain command batching")
    parser.add_argument("--v77-ge-matrix", action="store_true", help="Exact integer GE matrix run optimization")
    parser.add_argument("--v76-uniform-groups", action="store_true", help="Exact cached world/bone uniform groups at native resolution")
    parser.add_argument("--v75-dma-overlap", action="store_true", help="Exact overlapping contiguous DMA without temporary staging")
    parser.add_argument("--v73-hot-profile", action="store_true", help="Use authenticated sampled native game-code timing, exclude HLE import costs")
    parser.add_argument("--v72-native-pacing", action="store_true", help="Skip redundant refresh for late preserved frames (native resolution only)")
    parser.add_argument("--v71-texture-compare", action="store_true", help="Exact ARM multiple-load texture comparison (native resolution only)")
    parser.add_argument("--v70-vram-account", action="store_true", help="Exact bulk VRAM accounting (native resolution only)")
    parser.add_argument("--native-resolution", action="store_true", help="Full PSP framebuffer, native 3DS output, exact packed vertices; no reduced effects or temporal reuse")
    parser.add_argument("--v67-async-queue", action="store_true", help="Experimental asynchronous immutable vertex snapshot queue on core 2")
    parser.add_argument("--v68-geometry-epochs", "--v74-native-epochs", action="store_true", help="Experimental exact RAM page proofs for native texture and geometry comparisons")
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
    parser.add_argument("--v196-native-profile",choices=("v182","v188","v190"),help="Experimental original-only native performance candidate; generates exact merged pair locally")
    parser.add_argument("--v194-quad",choices=("LOAD","LOAD_STORE"),help="Optional experimental native VFPU quad path; requires V196")
    parser.add_argument("--v539-native",action="store_true",help="V539 experimental exact multi-strip PICA200 bridge; native resolution")
    parser.add_argument("--atrac-cache-mib",type=int,choices=(0,128,256,2048),default=0,help="Optional verified local audio cache size; 0 keeps V581 base")
    parser.add_argument("--compact-audio",action="store_true",help="Lossless smaller local certified ATRAC PCM cache")
    parser.add_argument("--native-avc-fast",action="store_true",help="Exact native 480x272 AVC conversion (V670)")
    parser.add_argument("--cache-prefetch",action="store_true",help="Optional exact cache read-ahead on permitted New3DS worker (V690)")
    parser.add_argument("--stable-abi",action="store_true",help="Attested codec enum and shared snapshot ABI consistency (V760)")
    parser.add_argument("--touch-hud",action="store_true",help="Original Ben10 bottom-screen touch Omnitrix and HUD (V790)")
    parser.add_argument("--audio-cadence",action="store_true",help="V820 sustained original short PCM cadence (New3DS)")
    parser.add_argument("--packed-audio",action="store_true",help="V828 exact ARM11 optimized audio search")
    parser.add_argument("--ordered-audio",action="store_true",help="V935 exact history-centered audio search")
    parser.add_argument("--exact-textures",action="store_true",help="Build certified original local texture bank")
    parser.add_argument("--v523-native",action="store_true",help="V523 experimental native GPU arrays and physical index budget; original graphics")
    parser.add_argument("--v503-native",action="store_true",help="V503 experimental original raw-resident GPU, shared PCM buffers and adaptive core3")
    parser.add_argument("--v474-native",action="store_true",help="V474: shared PSP thread stacks, WAD diagnostics and compact original PCM")
    parser.add_argument("--v465-native",action="store_true",help="V465: V451 native profile with repeat-tested O3 and GCSE ARM11 AOT compilation")
    parser.add_argument("--v451-native",action="store_true",help="Repeat-tested V451 original native resolution, optional fourth-core copy and exact audio/GE paths")
    parser.add_argument("--v365-native",action="store_true",help="Repeat-tested V365 native resolution profile with exact ARM11 burst copy and group tape")
    parser.add_argument("--v313-native",action="store_true",help="Lean native resolution/PCM/GE worker profile with production feature census disabled")
    parser.add_argument("--v198-pcm-bulk",action="store_true",help="Experimental bit-exact native PCM conversion; requires V196")
    parser.add_argument("--sd-layout", action="store_true", help="Create verified private SD-card directory; 3dsx-only mode skips resources")
    args = parser.parse_args()
    if args.cache_prefetch and not (args.compact_audio and args.native_avc_fast and args.v539_native): parser.error("--cache-prefetch requires V672 compact native profile")
    if args.stable_abi and not (args.cache_prefetch and args.ffmpeg_prefix): parser.error("--stable-abi requires V692 cache profile and codec SDK")
    if args.touch_hud and not args.stable_abi: parser.error("--touch-hud requires V760 native profile")
    if args.audio_cadence and not args.touch_hud: parser.error("--audio-cadence requires touch HUD profile")
    if args.packed_audio and not args.audio_cadence: parser.error("--packed-audio requires sustained cadence profile")
    if args.ordered_audio and not args.packed_audio: parser.error("--ordered-audio requires packed audio profile")
    if args.exact_textures and not args.v539_native: parser.error("--exact-textures requires --v539-native")
    if args.v539_native: args.v523_native=True
    if args.v523_native: args.v503_native=True
    if args.v503_native: args.v474_native=True;args.v81_extended_heap=True
    if args.v474_native: args.v465_native=True
    if args.v465_native:
        if args.v82_aot_schedule: parser.error("--v465-native uses the verified unscheduled AOT profile")
        args.v451_native=True
    if args.v451_native:
        args.v365_native=True
    if args.v365_native:
        args.v313_native=True
    if args.v313_native:
        if args.v196_native_profile not in (None,"v190") or args.v194_quad:
            parser.error("--v313-native requires V190 original native profile without alternative VFPU")
        args.v196_native_profile="v190";args.v198_pcm_bulk=True
    if args.v198_pcm_bulk and not args.v196_native_profile:
        parser.error("--v198-pcm-bulk requires --v196-native-profile")
    if args.v194_quad and not args.v196_native_profile:
        parser.error("--v194-quad requires --v196-native-profile")
    if args.v196_native_profile:
        if any((args.v171_vm_census,args.v162_wide_units,args.v85_small_units,args.software_ge,args.ge_worker,args.v64_parallel_pack,args.v67_async_queue,args.v68_geometry_epochs,args.v91_group_words,args.v93_group_fpu,args.v86_copy_loop,args.v95_ge_hazard,args.v97_chain_profile,args.quick_build,args.keep_transfer_records,args.v62_reference,args.v130_native_leaf,args.v73_hot_profile)):
            parser.error("V196 profile conflicts with diagnostic/alternative native options")
        args.revision=55
        args.native_resolution=args.v129_snapshot_overlap=args.v126_framebuffer_authority=args.v133_full_session=True
        args.v70_vram_account=args.v71_texture_compare=args.v72_native_pacing=args.v75_dma_overlap=args.v76_uniform_groups=args.v77_ge_matrix=args.v78_ge_plain=True
        args.iso_cache=True;args.iso_cache_mib=4;args.aot_opt="speed"
        args.gpu_first_v5=args.offline_plan_v6=args.raster_v7=True
    started=time.monotonic()
    if args.v68_geometry_epochs and (args.revision!=55 or args.software_ge or not args.native_resolution):
        parser.error("V74 geometry page proof requires revision 55 PICA200 in native resolution")
    if args.v67_async_queue: args.v64_parallel_pack=True
    if args.v171_vm_census and not args.v129_snapshot_overlap:
        parser.error("--v171-vm-census requires --v129-snapshot-overlap")
    if args.v133_full_session and not args.v129_snapshot_overlap:
        parser.error("--v133-full-session requires --v129-snapshot-overlap")
    if args.v126_framebuffer_authority and not args.v129_snapshot_overlap:
        parser.error("--v126-framebuffer-authority requires --v129-snapshot-overlap")
    if args.v129_snapshot_overlap and (args.revision!=55 or not args.native_resolution or args.software_ge or
        args.ge_worker or args.v64_parallel_pack or args.v67_async_queue or args.v68_geometry_epochs or
        args.v91_group_words or args.v93_group_fpu or args.v86_copy_loop or args.v95_ge_hazard or args.v97_chain_profile or
        args.quick_build or args.keep_transfer_records):
        parser.error("--v129-snapshot-overlap requires revision 55 production native PICA200, exclusive core2 and ungrouped AOT")
    if args.v162_wide_units and (args.revision!=55 or not args.native_resolution or args.software_ge or
        args.v85_small_units or args.v130_native_leaf or args.v97_chain_profile or args.v105_direct_profile or
        args.quick_build or args.keep_transfer_records):
        parser.error("--v162-wide-units requires exact revision 55 production native AOT, no 16 KiB-specific leaf or diagnostic")
    if args.v130_native_leaf and (args.revision!=55 or not args.native_resolution or args.software_ge or
        args.v97_chain_profile or args.v85_small_units or args.v86_copy_loop or args.quick_build or args.keep_transfer_records):
        parser.error("--v130-native-leaf requires revision 55 original production AOT with baseline unit layout")
    if args.v82_aot_schedule and (not args.native_resolution or args.quick_build): parser.error("--v82-aot-schedule requires production native resolution (not quick build)")
    if args.v81_extended_heap and not args.native_resolution: parser.error("--v81-extended-heap requires --native-resolution")
    if args.new3ds_cia and not args.native_resolution: parser.error("--new3ds-cia requires --native-resolution")
    if args.v83_ge_state and not args.native_resolution: parser.error("--v83-ge-state requires --native-resolution")
    if args.v84_pack_indices and not args.native_resolution: parser.error("--v84-pack-indices requires --native-resolution")
    if args.v101_index_cache and (not args.native_resolution or args.ge_worker or args.v84_pack_indices): parser.error("--v101-index-cache requires direct native resolution and includes V84")
    if args.v103_direct_triangles and (not args.native_resolution or args.ge_worker): parser.error("--v103-direct-triangles requires direct native resolution")
    if args.v105_direct_profile and not args.v97_chain_profile: parser.error("--v105-direct-profile requires --v97-chain-profile")
    if args.v96_compare64 and (not args.native_resolution or not args.v71_texture_compare): parser.error("--v96-compare64 requires native resolution and --v71-texture-compare")
    if args.v95_ge_hazard and (not args.v88_ge_window or not args.v70_vram_account or args.v91_group_words or args.v93_group_fpu or args.v86_copy_loop): parser.error("--v95-ge-hazard requires V88, V70 and original ungrouped AOT")
    if args.v97_chain_profile and (not args.native_resolution or args.v85_small_units): parser.error("--v97-chain-profile requires native resolution and baseline 16 KiB runtime")
    if args.v94_quiet_gpu_timing and not args.native_resolution: parser.error("--v94-quiet-gpu-timing requires native resolution")
    if args.v93_group_fpu and not args.v91_group_words: parser.error("--v93-group-fpu requires --v91-group-words")
    if args.v91_group_words and (not args.native_resolution or args.quick_build or args.keep_transfer_records or args.v62_reference or args.v86_copy_loop or args.ge_worker): parser.error("--v91-group-words requires production native AOT and independent A/B without V86")
    if args.v90_material_batch and not args.native_resolution: parser.error("--v90-material-batch requires native resolution")
    if args.v88_ge_window and (not args.native_resolution or args.ge_worker): parser.error("--v88-ge-window requires synchronous native GE")
    if args.v87_clut_token and (not args.native_resolution or args.ge_worker): parser.error("--v87-clut-token requires direct native GE")
    if args.v86_copy_loop and (not args.native_resolution or args.quick_build or args.keep_transfer_records or args.v62_reference): parser.error("--v86-copy-loop requires production original native AOT")
    if args.v85_small_units and (not args.native_resolution or args.quick_build): parser.error("--v85-small-units requires production native resolution")
    if args.v78_ge_plain and not args.native_resolution: parser.error("--v78-ge-plain requires --native-resolution")
    if args.v77_ge_matrix and not args.native_resolution: parser.error("--v77-ge-matrix requires --native-resolution")
    if args.v76_uniform_groups and not args.native_resolution: parser.error("--v76-uniform-groups requires --native-resolution")
    if args.v75_dma_overlap and (not args.native_resolution or not args.v70_vram_account): parser.error("--v75-dma-overlap requires --native-resolution and --v70-vram-account")
    if args.v73_hot_profile and not args.native_resolution: parser.error("--v73-hot-profile requires --native-resolution")
    if args.v72_native_pacing and not args.native_resolution: parser.error("--v72-native-pacing requires --native-resolution")
    if args.v71_texture_compare and not args.native_resolution: parser.error("--v71-texture-compare requires --native-resolution")
    if args.v70_vram_account and not args.native_resolution: parser.error("--v70-vram-account requires --native-resolution")
    if args.native_resolution and (args.revision!=55 or args.software_ge or args.v42_fast or args.v44_effects):
        parser.error("--native-resolution requires revision 55 PICA200 without reduced resolution/effects")
    if args.v66_matrix_ct and (args.revision!=55 or args.v62_reference or args.keep_transfer_records):
        parser.error("V66 matrix specialization requires V63 production revision 55")
    if args.v64_parallel_pack and (args.revision!=55 or args.software_ge or args.v62_reference or args.keep_transfer_records):
        parser.error("V64 parallel pack requires V63 production PICA200 revision 55")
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
    epochs_enabled = (args.revision == 40 and not args.v40_no_epochs) or (args.revision == 41 and args.v41_epochs) or args.v68_geometry_epochs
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
    if (args.v129_snapshot_overlap or args.v130_native_leaf) and digest!="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee":
        parser.error("Experimental V129/V130 requires the authenticated original Ben 10 BOOT identity")
    if args.new3ds_cia and digest!="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee":
        parser.error("Reviewed New 3DS CIA requires the original supported Ben 10 BOOT identity")
    title=game_title(iso,args.sevenzip)
    commit=source_revision(ROOT)
    version="V41.2" if args.revision==41 else f"V{args.revision}"
    v63 = args.revision == 55 and not args.v62_reference and not args.keep_transfer_records
    if args.revision==55: version="V65-MC" if args.v64_parallel_pack else ("V63-AOT" if v63 else "V62-GE")
    if args.v66_matrix_ct: version="V66-VFPU-MC" if args.v64_parallel_pack else "V66-VFPU"
    if args.v67_async_queue: version="V67-QUEUE"
    if args.native_resolution: version="V69-NATIVE-MC" if args.v64_parallel_pack else "V69-NATIVE"
    if args.v70_vram_account: version="V70-NATIVE-VRAM"
    if args.v71_texture_compare: version="V71-NATIVE-TEX-VRAM" if args.v70_vram_account else "V71-NATIVE-TEX"
    if args.v72_native_pacing: version="V72-NATIVE-PACE"
    if args.v73_hot_profile: version="V73-NATIVE-PROFILE"
    if args.v68_geometry_epochs: version="V74-NATIVE-EPOCH"
    if args.v75_dma_overlap: version="V75-NATIVE-DMA"
    if args.v76_uniform_groups: version="V76-NATIVE-UNIF"
    if args.v77_ge_matrix: version="V77-NATIVE-MATRIX"
    if args.v78_ge_plain: version="V78-NATIVE-GE"
    if args.v81_extended_heap: version="V81-NATIVE-HEAP"
    if args.v82_aot_schedule: version="V82-NATIVE-AOT-SCHEDULE"
    if args.v83_ge_state: version="V83-NATIVE-STATE"
    if args.v84_pack_indices: version="V84-NATIVE-INDICES"
    if args.v85_small_units: version="V85-NATIVE-8K"
    if args.v87_clut_token: version="V87-NATIVE-CLUT"
    if args.v88_ge_window: version="V88-GE-WINDOW-DIAGNOSTIC"
    if args.v90_material_batch: version="V90-NATIVE-BATCH"
    if args.v91_group_words: version="V91-NATIVE-GROUP-WORDS"
    if args.v93_group_fpu: version="V93-NATIVE-GROUP-FPU"
    if args.v94_quiet_gpu_timing: version="V94-NATIVE-QUIET-GPU"
    if args.v96_compare64: version="V96-NATIVE-COMPARE64"
    if args.v101_index_cache: version="V101-NATIVE-INDEX-CACHE"
    if args.v103_direct_triangles: version="V103-NATIVE-DIRECT-TRIANGLES"
    if args.v95_ge_hazard or args.v97_chain_profile: version="V95-V97-DIAGNOSTIC"
    if args.v105_direct_profile: version="V105-DIRECT-CHAIN-DIAGNOSTIC"

    if args.v86_copy_loop: version="V86-NATIVE-COPY"
    if args.v129_snapshot_overlap: version="V129-EXPERIMENTAL-PUMP-OVERLAP"
    if args.v171_vm_census: version="V171-VM-CENSUS-DIAGNOSTIC"
    if args.v130_native_leaf: version="V130-EXPERIMENTAL-ORIGINAL-LEAF"
    if args.v162_wide_units: version="V162-WIDE-AOT-EXPERIMENTAL"
    if args.v196_native_profile: version="V196-"+args.v196_native_profile.upper()+("-QUAD" if args.v194_quad else "")
    if args.v313_native: version="V313-NATIVE-NOCENSUS"
    if args.v365_native: version="V365-CLEAN-ARM11-BURST-COPY"
    if args.v451_native: version="V451-CORE3"
    if args.v465_native: version="V465-O3-GCSE"
    if args.v474_native: version="V474-WAD-MEM"
    if args.v503_native: version="V465-V503-COMPOSITE"
    if args.v523_native: version="V465-V509-V522-INDEX-COMPACT"
    if args.v539_native: version="V465-V509-V581-ATPCM"
    if args.exact_textures: version="V465-V509-V608-EXACT-ASSETS"
    if args.compact_audio: version="V465-V509-V642-COMPACT-APZ"
    if args.native_avc_fast: version="V465-V509-V672-AVC-ROW"
    if args.cache_prefetch: version="V465-V509-V692-CACHE-AHEAD"
    if args.stable_abi: version="V465-V509-V760-ABI-CONSISTENT"
    if args.touch_hud:
        if digest!="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee": raise ValueError("Touch HUD requires the supported original Ben10 executable")
        version="V465-V509-V790-TOUCH-HUD"
    if args.audio_cadence: version="V465-V509-V820-AUDIO-CADENCE"
    if args.packed_audio: version="V465-V509-V828-PACKED-AUDIO"
    if args.ordered_audio: version="V465-V509-V935-ORDERED-AUDIO"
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
        if os.name=="nt":
            # A portable directory may be moved after an interrupted build.
            # CMake caches absolute source/compiler/build paths. Do not reuse
            # or delete a host cache belonging to the previous location.
            host_identity="|".join((str(ROOT.resolve()),str(out.resolve()),str(shutil.which("cmake")),str(shutil.which("gcc")),str(shutil.which("g++"))))
            host=out/("host-tools-"+hashlib.sha256(host_identity.encode("utf-8")).hexdigest()[:12])
            print("Portable host cache:",host,flush=True)
        else:
            host = out / "host-tools"
        run("cmake", "-S", ROOT, "-B", host, "-DCMAKE_BUILD_TYPE=Release",
            "-DBUILD_TESTING=OFF", "-DBEN10_BUILD_REUSABLE_PSP_HLE=OFF",
            "-DBEN10_BUILD_PSPRECOMP_TESTS=OFF")
        run("cmake", "--build", host, "--config", "Release", "--target",
            "psp_recomp", "--parallel", args.jobs)
        recompiler = find_recompiler(host)
    generated = work / "generated"
    production_options = codegen_options(args.revision, args.keep_transfer_records, omit_memory_pc=v63)
    if args.v66_matrix_ct: production_options.append("--vfpu-matrix-ct")
    # Generator identity is the executable, not the entire runtime commit.
    unit_span=8192 if args.v85_small_units else (32768 if args.v162_wide_units else 16384)
    aot_key={"boot":digest,"generator":file_hash(recompiler),"base":BASE,"unit":unit_span,"options":production_options}
    group_min_store=2 if epochs_enabled else 4
    group_min_load=3
    if args.v91_group_words:
        aot_key["word_group_schema"]=file_hash(ROOT/"tools/psp_group_words_v91.py")
        aot_key["word_group_min"]=[group_min_store,group_min_load]
        aot_key["group_fpu"]=args.v93_group_fpu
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
        def generate_production(stage):
            run(recompiler,elf,"--auto",stage,BASE,str(unit_span),*production_options)
            if args.v91_group_words:
                from psp_group_words_v91 import rewrite_generated
                print("V91 exact grouped word access:",rewrite_generated(stage,group_min_store,group_min_load,args.v93_group_fpu),flush=True)
        reused=generate_cached(generated,aot_key,generate_production,args.build_mode=="clean")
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
                codegen_audit=audit_generated(generated,"--no-transfer-records" in production_options, v63)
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
            if args.v73_hot_profile and (profile_path != iso.with_name("hot-pc-time-profile.txt") or not read_profile(profile_path,digest)):
                raise ValueError("V73 requires a valid game-matched hot-pc-time-profile.txt beside the ISO")
            hot_key=[audit_key,file_hash(profile_path) if profile_path.is_file() else None,file_hash(ROOT/"tools/psp_aot_profile.py"),args.revision,args.v73_hot_profile]
            hot_file=generated/"generated_aot_hot.cmake"
            previous=read_marker(hot_cache) if reused else {}
            if previous.get("key")==hot_key and hot_file.is_file() and file_hash(hot_file)==previous.get("sha"):
                hot_units=previous["units"]
                print("Hot profile cache HIT",flush=True)
            else:
                hot_units=prepare_hot_units(generated,profile_path,digest,use_spans=args.revision>=25,exclude_imports=args.v73_hot_profile)
                if args.v73_hot_profile and not hot_units: raise ValueError("V73 has no sampled generated-code units after excluding HLE imports")
                marker(hot_cache,dict(key=hot_key,sha=file_hash(hot_file),units=hot_units))
            print(f"Sampled-PC AOT profile: {len(hot_units)} hot units; source={profile_path.name} (no match = baseline)", flush=True)
        if pending is not None: pending.result()
    pair_dir=None
    if args.v196_native_profile:
        from psp_builder_pair_v196 import prepare_pair
        pair_dir=prepare_pair(work,elf,generated,recompiler,BASE,production_options,run,args.build_mode=="clean")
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
    if v63: build_variant+="-v63"
    if args.v64_parallel_pack: build_variant+="-mc"
    if args.v66_matrix_ct: build_variant+="-vfpu"
    if args.v67_async_queue: build_variant+="-async67"
    if args.native_resolution: build_variant+="-native69"
    if args.v70_vram_account: build_variant+="-vram70"
    if args.v71_texture_compare: build_variant+="-tex71"
    if args.v72_native_pacing: build_variant+="-pace72"
    if args.v73_hot_profile: build_variant+="-profile73"
    if args.v68_geometry_epochs: build_variant+="-epoch68"
    if args.v75_dma_overlap: build_variant+="-dma75"
    if args.v76_uniform_groups: build_variant+="-uniform76"
    if args.v77_ge_matrix: build_variant+="-matrix77"
    if args.v78_ge_plain: build_variant+="-plain78"
    if args.v81_extended_heap: build_variant+="-heap81"
    if args.v82_aot_schedule: build_variant+="-sched82"
    if args.v83_ge_state: build_variant+="-state83"
    if args.v84_pack_indices: build_variant+="-indices84"
    if args.v85_small_units: build_variant+="-unit8k85"
    if args.v162_wide_units: build_variant+="-wide162"
    if args.v87_clut_token: build_variant+="-clut87"
    if args.v88_ge_window: build_variant+="-window88"
    if args.v90_material_batch: build_variant+="-batch90"
    if args.v91_group_words: build_variant+="-group91"
    if args.v93_group_fpu: build_variant+="-fpu93"
    if args.v94_quiet_gpu_timing: build_variant+="-quiet94"
    if args.v101_index_cache: build_variant+="-indices101"
    if args.v103_direct_triangles: build_variant+="-direct103"
    if args.v105_direct_profile: build_variant+="-chain105"
    if args.v96_compare64: build_variant+="-cmp96"
    if args.v95_ge_hazard: build_variant+="-hazard95"
    if args.v97_chain_profile: build_variant+="-chain97"

    if args.v86_copy_loop: build_variant+="-copy86"
    if args.v129_snapshot_overlap: build_variant+="-snapshot129"
    if args.v171_vm_census: build_variant+="-vmcensus171"
    if args.v196_native_profile: build_variant+="-native196-"+args.v196_native_profile+("-"+args.v194_quad.lower() if args.v194_quad else "")+("-pcm198" if args.v198_pcm_bulk else "")
    if args.v313_native: build_variant+="-v313-lean"
    if args.v365_native: build_variant+="-v365-burst"
    if args.v451_native: build_variant+="-v451-core3"
    if args.v465_native: build_variant+="-o3gcse465"
    if args.v474_native: build_variant+="-wad474"
    if args.v503_native: build_variant+="-audio480-retime481-core3482-raw503"
    if args.v523_native: build_variant+="-arrays523"
    if args.v539_native: build_variant+="-bridge539-atrac581"
    if args.exact_textures: build_variant+="-exacttex608"
    if args.v130_native_leaf: build_variant+="-leaf130"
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
    configure_args=(*generator_args(arm, bool(arm_cmake)), "-S", ROOT / "platform/3ds-ben10", "-B", arm,
        "-DCMAKE_TOOLCHAIN_FILE=" + str(toolchain), "-DCMAKE_BUILD_TYPE=Release",
        "-DPSP_BUILD_GENERIC_ISO_LAUNCHER=ON", "-DPSP_GENERIC_AOT=ON",
        "-DPSP_GENERIC_AOT_PICA200=" + ("OFF" if args.software_ge else "ON"),
        "-DPSP_NEW3DS_GE_WORKER=" + ("ON" if args.ge_worker else "OFF"),
        "-DPSP_ISO_CACHE=" + ("ON" if args.iso_cache else "OFF"),
        "-DPSP_ISO_CACHE_MIB=" + str(args.iso_cache_mib),
        "-DBEN10_AOT_OPT=" + (("-O2" if args.aot_opt=="speed" else "-Os") + " -fno-gcse " + ("-fschedule-insns -fschedule-insns2" if args.v82_aot_schedule else "-fno-schedule-insns -fno-schedule-insns2")),
        "-DPSP_FAST_GRAPHICS=ON",
        "-DPSP_NATIVE_V19=" + ("ON" if args.revision >= 19 else "OFF"),
        "-DPSP_V40_NO_EPOCHS=" + ("ON" if not epochs_enabled else "OFF"),
        "-DPSP_BUILD_VERSION=" + version, "-DPSP_BUILD_COMMIT=" + commit,
        "-DPSP_GE_V55=" + ("ON" if args.revision == 55 else "OFF"),
        "-DPSP_AOT_KEEP_TRACE=" + ("ON" if args.keep_transfer_records else "OFF"),
        "-DPSP_V64_PARALLEL_PACK=" + ("ON" if args.v64_parallel_pack else "OFF"),
        "-DPSP_V67_ASYNC_DEFAULT=" + ("ON" if args.v67_async_queue else "OFF"),
        "-DPSP_V69_NATIVE_RESOLUTION=" + ("ON" if args.native_resolution else "OFF"),
        "-DPSP_V70_VRAM_ACCOUNT=" + ("ON" if args.v70_vram_account else "OFF"),
        "-DPSP_V75_DMA_OVERLAP=" + ("ON" if args.v75_dma_overlap else "OFF"),
        "-DPSP_V76_UNIFORM_GROUPS=" + ("ON" if args.v76_uniform_groups else "OFF"),
        "-DPSP_V77_GE_MATRIX=" + ("ON" if args.v77_ge_matrix else "OFF"),
        "-DPSP_V83_GE_STATE=" + ("ON" if args.v83_ge_state else "OFF"),
        "-DPSP_V84_PACK_INDICES=" + ("ON" if args.v84_pack_indices else "OFF"),
        "-DPSP_V101_INDEX_CACHE=" + ("ON" if args.v101_index_cache else "OFF"),
        "-DPSP_V112_NULL_FINISH_CENSUS=" + ("ON" if args.v129_snapshot_overlap else "OFF"),
        "-DPSP_V114_SNAPSHOT_BINDING=" + ("ON" if args.v129_snapshot_overlap else "OFF"),
        "-DPSP_V117_SNAPSHOT_REPLAY=" + ("ON" if args.v129_snapshot_overlap else "OFF"),
        "-DPSP_V119_SNAPSHOT_WORKER=" + ("ON" if args.v129_snapshot_overlap else "OFF"),
        "-DPSP_V130_NATIVE_LEAF=" + ("ON" if args.v130_native_leaf else "OFF"),
        "-DPSP_V103_DIRECT_TRIANGLES=" + ("ON" if args.v103_direct_triangles else "OFF"),
        "-DPSP_V105_DIRECT_PROFILE=" + ("ON" if args.v105_direct_profile else "OFF"),
        "-DPSP_V96_COMPARE_64=" + ("ON" if args.v96_compare64 else "OFF"),
        "-DPSP_V95_GE_HAZARD=" + ("ON" if args.v95_ge_hazard else "OFF"),
        "-DPSP_V97_CHAIN_PROFILE=" + ("ON" if args.v97_chain_profile else "OFF"),
        "-DPSP_V94_QUIET_GPU_TIMING=" + ("ON" if args.v94_quiet_gpu_timing else "OFF"),
        "-DPSP_V93_GROUP_FPU=" + ("ON" if args.v93_group_fpu else "OFF"),
        "-DPSP_V91_GROUP_WORDS=" + ("ON" if args.v91_group_words else "OFF"),
        "-DPSP_V90_MATERIAL_BATCH=" + ("ON" if args.v90_material_batch else "OFF"),
        "-DPSP_V88_GE_WINDOW=" + ("ON" if args.v88_ge_window else "OFF"),
        "-DPSP_V87_CLUT_TOKEN=" + ("ON" if args.v87_clut_token else "OFF"),
        "-DPSP_V86_COPY_LOOP=" + ("ON" if args.v86_copy_loop else "OFF"),
        "-DPSP_V85_SMALL_UNITS=" + ("ON" if args.v85_small_units else "OFF"),
        "-DPSP_V162_WIDE_UNITS=" + ("ON" if args.v162_wide_units else "OFF"),
        "-DPSP_V78_GE_PLAIN=" + ("ON" if args.v78_ge_plain else "OFF"),
        "-DPSP_NEW3DS_CIA=" + ("ON" if args.new3ds_cia else "OFF"),
        "-DPSP_V81_EXTENDED_HEAP=" + ("ON" if args.v81_extended_heap else "OFF"),
        "-DPSP_V71_TEXTURE_COMPARE=" + ("ON" if args.v71_texture_compare else "OFF"),
        "-DPSP_V72_NATIVE_PACING=" + ("ON" if args.v72_native_pacing else "OFF"),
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
        "-DPSP_V68_GEOMETRY_EPOCH=" + ("ON" if args.v68_geometry_epochs else "OFF"),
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
    if args.v171_vm_census:
        configure_args+=("-DPSP_V152_NO_STARVATION=ON","-DPSP_V153_DIRECT_REF=ON","-DPSP_V157_VM_UNPACK=ON","-DPSP_V158_DIRECT_LEAF=ON","-DPSP_V149_GE_MIXED=ON","-DPSP_V171_VM_CENSUS=ON")
    if args.v196_native_profile:
        configure_args+=("-DPSP_V152_NO_STARVATION=ON","-DPSP_V153_DIRECT_REF=ON","-DPSP_V157_VM_UNPACK=ON","-DPSP_V158_DIRECT_LEAF=ON","-DPSP_V149_GE_MIXED=ON","-DPSP_V171_VM_CENSUS=OFF","-DPSP_V174_PAIR_DIR="+str(pair_dir),"-DPSP_V176_REGCACHE="+("ON" if args.v196_native_profile=="v188" else "OFF"),"-DPSP_V190_REGPAIR="+("4,16" if args.v196_native_profile=="v190" else ""),"-DPSP_V184_SPLIT_STATE="+("OFF" if args.v196_native_profile=="v182" else "ON"),"-DPSP_V194_QUAD="+(args.v194_quad or ""),"-DPSP_V198_PCM_BULK="+("ON" if args.v198_pcm_bulk else "OFF"))
    if args.v313_native:
        configure_args+=("-DPSP_V313_NO_CENSUS=ON","-DPSP_V246_PACKED_TAPE=ON","-DPSP_V250_GROUP_TAPE=ON","-DPSP_V256_TEXTURE_TOKENS=ON","-DPSP_V257_GEOMETRY_TOKENS=ON","-DPSP_V293_QA_LOG=ON","-DPSP_V302_EXPOSURE=OFF","-DPSP_V304_HYBRID_MEMORY=OFF","-DPSP_V308_FULL_PARSER=OFF")
    if args.v365_native:
        # Match the clean original V365 test build; exclude diagnostic/dirty-track paths.
        configure_args+=("-DPSP_V360_GE_PROFILE=OFF","-DPSP_V362_SNAPSHOT_EPOCH=OFF","-DPSP_V364_TRACKED_STORES=OFF","-DPSP_V356_HOT_DISPATCH=OFF","-DPSP_V288_CLOCK_PROFILE=OFF","-DPSP_V289_DISPLAY_PROFILE=OFF","-DPSP_V270_HLE_PROFILE=OFF","-DPSP_V263_EXCLUSIVE_PROFILE=OFF","-DPSP_V333_DIRECT_LEAF=OFF","-DPSP_V324_SELECTIVE_LTO=OFF")
    if args.v451_native:
        # Released V451 exact original code, all alternate experiments disabled.
        configure_args+=('-DPSP_V374_PRUNE_DORMANT=ON','-DPSP_V376_BROAD_LEAF=OFF','-DPSP_V158_DIRECT_LEAF=OFF','-DPSP_V256_TEXTURE_TOKENS=OFF','-DPSP_V257_GEOMETRY_TOKENS=OFF','-DPSP_V378_MIN_RAM=OFF','-DPSP_V379_CONST_ADDRESS=OFF','-DPSP_V380_BLOCK_CACHE=OFF','-DPSP_V381_BATCH_CENSUS=OFF','-DPSP_V382_TEXTURE_CENSUS=OFF','-DPSP_V384_TEXTURE_PALETTE=OFF','-DPSP_V385_LAZY_PALETTE=OFF','-DPSP_V387_ALPHA_PALETTE=OFF','-DPSP_V389_WORLD_PALETTE=OFF','-DPSP_V391_UNOBSERVED_ALPHA=OFF','-DPSP_V392_PROMOTE_GPRS=OFF','-DPSP_V393_LATE_PALETTE=OFF','-DPSP_V394_MIXED_SPAN=OFF','-DPSP_V395_OWNER_TIME=OFF','-DPSP_V396_NATIVE_FULL=OFF','-DPSP_V397_TRANS_LEAF=OFF','-DPSP_V398_BLOCK_PROFILE=OFF','-DPSP_V399_VFPU_QUAD=OFF','-DPSP_V400_VFPU_COPY=OFF','-DPSP_V401_LOCAL_RETURNS=OFF','-DPSP_V402_DIRECT_MATRIX=OFF','-DPSP_V403_FORWARD=OFF','-DPSP_V404_UNIT31_SCHEDULE=OFF','-DPSP_V405_PGO=','-DPSP_V408_COMBINED=ON','-DPSP_V418_GENERIC_MEMORY=OFF','-DPSP_V419_SAS_STABLE=OFF','-DPSP_V420_VAG_CACHE=OFF','-DPSP_V421_SAS_PITCH=ON','-DPSP_V422_SAS_OUTPUT=OFF','-DPSP_V423_VAG_BLOCK=ON','-DPSP_V424_VAG_LEVEL=ON','-DPSP_V425_VAG_DSP=OFF','-DPSP_V426_SAS_COMBINED=OFF','-DPSP_V427_SAS_PAIR=OFF','-DPSP_V428_SNAPSHOT_LOOKUP=ON','-DPSP_V429_SNAPSHOT_ADD=ON','-DPSP_V430_OWNER_V421=OFF','-DPSP_V431_BLOCK_PROFILE=OFF','-DPSP_V432_UNIT24_SPAN=OFF','-DPSP_V433_UNIT24_COMBINED=OFF','-DPSP_V434_BLOCK_PROFILE=OFF','-DPSP_V435_BLOCK_PROFILE=OFF','-DPSP_V436_UNIT0_LOOP=OFF','-DPSP_V437_HOT_SPAN=OFF','-DPSP_V438_VM_DISPATCH=OFF','-DPSP_V439_VM_CENSUS=OFF','-DPSP_V440_VM_DENSE=OFF','-DPSP_V441_PARALLEL_BURST=ON','-DPSP_V442_AUDIO_FLUSH=OFF','-DPSP_V443_BALANCED_BURST=OFF','-DPSP_V444_BLOCK_PROFILE=OFF','-DPSP_V445_GE_PACK=ON','-DPSP_V446_GPU_FLUSH=OFF','-DPSP_V447_COMBINED=ON','-DPSP_V448_INDEX_ONLY=OFF','-DPSP_V449_GE_BURST=OFF','-DPSP_V450_CORE3_COPY=ON','-DPSP_V451_CORE3_PROBE=ON')
    if args.v474_native: configure_args+=("-DPSP_V474_WAD_PROBE=ON",)
    if args.v503_native:
        configure_args+=("-DPSP_V482_ADAPTIVE_CORE3=ON","-DPSP_V452_CORE3_HALF=OFF","-DPSP_V486_SKIP_CENSUS=ON","-DPSP_V495_RAW_VERTEX=ON","-DPSP_V496_RAW_SCALE=ON","-DPSP_V497_RAW_RESIDENT=ON","-DPSP_V502_AUDITED_FORMATS=ON")
    else:
        configure_args+=("-DPSP_V482_ADAPTIVE_CORE3=OFF","-DPSP_V495_RAW_VERTEX=OFF","-DPSP_V496_RAW_SCALE=OFF","-DPSP_V497_RAW_RESIDENT=OFF","-DPSP_V502_AUDITED_FORMATS=OFF")
    configure_args+=("-DPSP_V606_EXACT_TEXTURE="+("ON" if args.exact_textures else "OFF"),)
    if args.v465_native:
        # Replace rather than duplicate the compiler cache argument.
        configure_args=tuple("-DBEN10_AOT_OPT=-O3 -fgcse -fno-schedule-insns -fno-schedule-insns2" if isinstance(item,str) and item.startswith("-DBEN10_AOT_OPT=") else item for item in configure_args)
    if args.quick_build:
        configure_args+=("-DPSP_QUICK_BUILD=ON","-DPSP_NATIVE_LTO_V16=OFF","-DBEN10_AOT_OPT=-O1 -fno-gcse -fno-schedule-insns -fno-schedule-insns2")
    config_marker=arm/"pspr-config.json"
    if args.new3ds_cia and args.makerom:
        if not args.makerom.is_file(): parser.error("makerom path is not a file")
        configure_args+=("-DBEN10_MAKEROM="+str(args.makerom.resolve()),)
    configure_args+=("-DPSP_V757_UNIFIED_ENUM_ABI="+("ON" if args.stable_abi else "OFF"),"-DPSP_V759_UNIFIED_SNAPSHOT_ABI="+("ON" if args.stable_abi else "OFF"))
    configure_args+=("-DPSP_V788_HUD_TRACE="+("ON" if args.touch_hud else "OFF"),"-DPSP_V789_HUD_ROUTER="+("ON" if args.touch_hud else "OFF"))
    configure_args+=("-DPSP_V932_AUDIO_ORDER="+("ON" if args.ordered_audio else "OFF"),)
    configure_key=[str(x) for x in configure_args]
    if (arm/"CMakeCache.txt").is_file() and read_marker(config_marker).get("args")==configure_key:
        print("ARM CMake configuration cache HIT; build system checks source dependencies.",flush=True)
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
    if args.native_resolution: variant="native"
    if args.v129_snapshot_overlap: variant+="-snapshot129"
    if args.v126_framebuffer_authority: variant+="-authority126"
    if args.v130_native_leaf: variant+="-leaf130"
    if args.v133_full_session: variant+="-full133"
    if args.v196_native_profile: variant+="-native196-"+args.v196_native_profile+("-"+args.v194_quad.lower() if args.v194_quad else "")+("-pcm198" if args.v198_pcm_bulk else "")
    if args.v313_native: variant+="-v313-lean"
    if args.v365_native: variant+="-v365-burst"
    if args.v451_native: variant+="-v451-core3"
    if args.v465_native: variant+="-o3gcse465"
    if args.v474_native: variant+="-wad474"
    if args.v503_native: variant+="-audio480-retime481-core3482-raw503"
    if args.v523_native: variant+="-arrays523"
    if args.v539_native: variant+="-bridge539-atrac581"
    if args.exact_textures: variant+="-exacttex608"
    if args.v162_wide_units: variant+="-wide162"
    if args.quick_build: variant+="-quick"
    output_variant = ("p" + hashlib.sha256(variant.encode("utf-8")).hexdigest()[:12]) if args.v523_native else variant
    output_version = "V581-NATIVE" if args.v539_native else ("V523-NATIVE" if args.v523_native else version)
    if args.exact_textures: output_version="V608-NATIVE"
    if args.native_avc_fast: output_version="V672-NATIVE"
    if args.cache_prefetch: output_version="V692-NATIVE"
    if args.stable_abi: output_version="V760-NATIVE"
    if args.touch_hud: output_version="V790-HUD"
    if args.audio_cadence: output_version="V820-AUDIO-HUD"
    if args.packed_audio: output_version="V828-PACKED-AUDIO-HUD"
    if args.ordered_audio: output_version="V935-ORDERED-AUDIO-HUD"
    output = work / (output_name(title,output_version,output_variant,commit) if args.result_file or args.revision>=42 else ("psp-aot-" + profile + ".3dsx"))
    shutil.copy2(executable, output)
    print("PSPR_DIAG stage=3dsx_copied",flush=True)
    cia_output=None
    if args.new3ds_cia:
        run_arm("--build", arm, "--target", "psp_iso_launcher_cia", "--parallel", args.jobs)
        packaged=arm/"psp-iso-launcher.cia"
        if not packaged.is_file() or not packaged.stat().st_size:
            raise ValueError("No valid CIA produced")
        cia_output=output.with_suffix(".cia")
        shutil.copy2(packaged,cia_output)
        # Capture only the structural validator's diagnostic (no ISO/guest data).
        print("PSPR_DIAG stage=cia_packaged",flush=True)
        check_cia=[sys.executable,str(ROOT/"tools/validate_ben10_cia.py"),"--cia",str(cia_output),"--expected-program-id","000400000B10B200"]
        checked=subprocess.run(check_cia,capture_output=True,text=True,stdin=subprocess.DEVNULL)
        if checked.returncode:
            detail=(checked.stderr.strip() or checked.stdout.strip() or "no validator detail").splitlines()[-1][:240]
            print("CIA validator failure: "+detail,flush=True)
            raise ValueError("CIA structural validation failed: "+detail)
        print(checked.stdout,flush=True)
        print("PSPR_DIAG stage=cia_validated",flush=True)
    manifest = {"diagnostic_only":args.v88_ge_window or args.v95_ge_hazard or args.v97_chain_profile,"v101_index_cache":args.v101_index_cache,"v103_direct_triangles":args.v103_direct_triangles,"v105_direct_profile":args.v105_direct_profile,"v96_compare64":args.v96_compare64,"v95_ge_hazard":args.v95_ge_hazard,"v97_chain_profile":args.v97_chain_profile,"v94_quiet_gpu_timing":args.v94_quiet_gpu_timing,"v93_group_fpu":args.v93_group_fpu,"v91_group_words":args.v91_group_words,"v91_min_words":[group_min_store,group_min_load] if args.v91_group_words else None,"v90_material_batch":args.v90_material_batch,"v88_ge_window":args.v88_ge_window,"v86_copy_loop":args.v86_copy_loop,"v87_clut_token":args.v87_clut_token,"v85_small_units":args.v85_small_units,"aot_unit_bytes":unit_span,"v84_pack_indices":args.v84_pack_indices,"v83_ge_state":args.v83_ge_state,"v82_aot_schedule":args.v82_aot_schedule,"v81_extended_heap":args.v81_extended_heap,"v78_ge_plain":args.v78_ge_plain,"v77_ge_matrix":args.v77_ge_matrix,"v76_uniform_groups":args.v76_uniform_groups,"v75_dma_overlap":args.v75_dma_overlap,"geometry_epoch":args.v68_geometry_epochs,"v73_hot_profile":args.v73_hot_profile,"v72_native_pacing":args.v72_native_pacing,"v71_texture_compare":args.v71_texture_compare,"v70_vram_account":args.v70_vram_account,"native_resolution":args.native_resolution,"core2_async_queue":args.v67_async_queue,"vfpu_matrix_ct":args.v66_matrix_ct,"core2_parallel_pack":args.v64_parallel_pack,"quick_build":args.quick_build,"game_title":title,"build_version":version,"source_commit":commit,"v42_fast":args.v42_fast,"v44_effects":args.v44_effects,"boot_path": name, "boot_sha256": digest, "load_base": BASE,
                "aot_translation_units": len(units), "aot_codegen": codegen_audit, "graphics": "software" if args.software_ge else "PICA200",
                "ge_worker_requested": args.ge_worker, "iso_cache": args.iso_cache,
                "iso_cache_mib": args.iso_cache_mib if args.iso_cache else 0,
                "aot_opt": args.aot_opt, "resource_pack": resource.name if resource and not loose else None, "resource_directory": resource.name if loose else None, "performance_revision": args.revision, "v40_memory_epochs": epochs_enabled, "v41_degenerate": args.v41_drop_degenerate, "hot_profile_source": profile_path.name if args.revision >= 24 else None, "hot_aot_units": hot_units, "scheduled_hot_units": hot_units[:8] if args.revision >= 40 else (hot_units[:4] if args.revision >= 39 else []), "raster_v7": args.raster_v7, "offline_plan_v6": args.offline_plan_v6,
                "iso_plan_blocks": len(plan_blocks), "iso_plan_source": plan_source, "gpu_first_v5": args.gpu_first_v5,
                "avc_decoder": bool(args.ffmpeg_prefix), "native_textures": native_textures, "native_geometry": native_geometry, "core2_read_ahead": args.revision >= 39 and loose,
                "3dsx_sha256": hashlib.sha256(output.read_bytes()).hexdigest(),
                "3dsx": output.name, "iso_sd_directory": "/3ds/psp-iso/"}
    # Do not write opt-in flags directly into the shared resource directory.
    # Separate named SD profile flags preserve existing baseline builds and
    # allow an identical resource installation to be tested/reverted.
    if args.v196_native_profile:
        manifest["v196_native_profile"]=args.v196_native_profile;manifest["v194_quad"]=args.v194_quad;manifest["v198_pcm_bulk"]=args.v198_pcm_bulk;manifest["experimental_profile"]=True
    if args.v313_native:
        manifest["ge_feature_census_default"]=False;manifest["v313_native"]=True
        manifest["physical_30fps_proven"]=False
    if args.stable_abi:
        abi=json.loads((arm/"v757-av-include/abi-proof.json").read_text(encoding="utf-8"))
        if not abi.get("matches") or abi.get("exact_ARM11_abi_fields") != 158: raise ValueError("Codec ABI proof absent or invalid")
        manifest["v760_abi_consistent"]=True
        manifest["v760_codec_abi_fields"]=abi["exact_ARM11_abi_fields"]
    print("PSPR_DIAG stage=manifest_created",flush=True)
    sd_flags=[]
    if args.v129_snapshot_overlap:
        sd_flags += ["ge-worker-enable.flag","v117-snapshot-replay.flag","v119-snapshot-worker.flag","v129-pump-overlap.flag"]
        if args.v171_vm_census: sd_flags += ["v171-vm-census.flag"]
    if args.v126_framebuffer_authority:
        sd_flags.append("v126-framebuffer-authority.flag")
    if args.v130_native_leaf:
        sd_flags.append("v130-native-leaf.flag")
    if args.v133_full_session:
        sd_flags.append("v133-all-gameplay.flag")
    if args.v365_native:
        sd_flags += ["v250-group-proof.flag","v365-snapshot-burst.flag"]
        manifest["v365_native"]=True
        manifest["physical_30fps_proven"]=False
    if args.v451_native:
        sd_flags += ["v399-vfpu-quad.flag","v400-copy-loop.flag","v403-forward.flag","v397-trans-leaf.flag","v401-local-returns.flag","v421-sas-pitch.flag","v342-audio-copy.flag","v441-parallel-burst.flag","v423-vag-block.flag","v424-vag-level.flag","v445-ge-pack.flag","v450-core3-copy.flag"]
        assert len(sd_flags)==20 and len(set(sd_flags))==20
        if args.v474_native:
            sd_flags += ["v474-shared-stack.flag","v473-audio-compact.flag"]
            assert len(sd_flags)==22 and len(set(sd_flags))==22
            manifest["v474_native"]=True;manifest["physical_wad_fix_proven"]=False
            if args.v503_native:
                sd_flags += ["v480-audio-pool.flag","v481-audio-retime.flag","v495-raw-vertex.flag","v497-raw-resident.flag"]
                assert len(sd_flags)==26 and len(set(sd_flags))==26
                manifest["v503_native"]=True;manifest["physical_30fps_proven"]=False;manifest["experimental_profile"]=True
                if args.v523_native:
                    sd_flags += ["v517-single-array.flag","v522-index-compact.flag"]
                    assert len(sd_flags)==28 and len(set(sd_flags))==28
                    manifest["v523_native"]=True;manifest["physical_30fps_proven"]=False;manifest["experimental_profile"]=True
                    if args.v539_native:
                        sd_flags += ["v539-strip-bridge.flag"]
                        assert len(sd_flags)==29 and len(set(sd_flags))==29
                        manifest["v539_native"]=True;manifest["physical_30fps_proven"]=False;manifest["experimental_profile"]=True
        manifest["v451_native"]=True
        if args.v465_native:
            manifest["v465_native"]=True;manifest["aot_compile_flags"]="-O3 -fgcse -fno-schedule-insns -fno-schedule-insns2"
        manifest["physical_30fps_proven"]=False
    # Optional exact cache, generated only from the owner's local resources.
    atrac_cache=None
    host_converter=os.environ.get("PSPR_ATRAC_HOST")
    if args.v539_native and args.sd_layout and loose and resource and host_converter and args.build_mode!="3dsx-only":
        try:
            from prepare_certified_cache import prepare
            cert=json.loads((ROOT/"tools/atrac-cache-certificate-v581.json").read_text())
            if args.atrac_cache_mib:
                from cache_profile import profile
                expanded=ROOT/"tools/atrac-cache-certificate-expanded.json"
                if expanded.is_file():
                    cert=profile(cert,json.loads(expanded.read_text()),args.atrac_cache_mib,shutil.disk_usage(work).free)
                else:
                    print("Expanded audio certificate unavailable; using base V581.",flush=True)

            sizes=",".join(str(t["frames"]*376) for t in cert["tracks"])
            inv=work/"atrac-cache-inventory.json"
            subprocess.run([sys.executable,str(ROOT/"tools/atrac_cache_inventory_v581.py"),str(resource),"--sizes",sizes,"--output",str(inv)],check=True)
            atrac_cache=prepare(resource,json.loads(inv.read_text()),Path(host_converter),work/"atrac-cache",cert)
            if atrac_cache["tracks"]:
                sd_flags.append("v578-atrac-fast.flag")
                manifest["v581_atrac_cache"]={"tracks":len(atrac_cache["tracks"]),"bytes":atrac_cache["bytes"],"local_only":True}
                if args.compact_audio:
                    try:
                        # Native Windows/MSYS2 C++ compiler, no external codec
                        # library or Python module required by the APZ tool.
                        cxx=os.environ.get("PSPR_HOST_CXX") or shutil.which("g++")
                        if not cxx:raise ValueError("Portable C++ compiler unavailable")
                        packer=work/("apz-pack-v641.exe" if os.name=="nt" else "apz-pack-v641")
                        inputs=[ROOT/"tools/apz_pack_v641.cpp",ROOT/"runtime/ben10/psp_apz_v639.hpp"]
                        stamp=work/"apz-pack-v641.sha256"
                        signature=hashlib.sha256(b"".join(p.read_bytes() for p in inputs)).hexdigest()
                        if not packer.is_file() or not stamp.is_file() or stamp.read_text()!=signature:
                            subprocess.run([str(cxx),"-std=c++17","-O3","-static-libstdc++","-static-libgcc","-I",str(ROOT/"runtime/ben10"),str(inputs[0]),"-o",str(packer)],check=True)
                            stamp.write_text(signature)
                        receipt=work/"atrac-cache-compact"/"manifest.json"
                        subprocess.run([sys.executable,str(ROOT/"tools/prepare_compact_cache_v641.py"),
                            str(work/"atrac-cache"),str(packer),str(work/"atrac-cache-compact"),"--proof",str(receipt)],check=True)
                        packed=json.loads(receipt.read_text(encoding="utf-8"))
                        if packed["tracks"]!=len(atrac_cache["tracks"]) or packed["compressed_bytes"]>=packed["original_bytes"]:
                            raise ValueError("Compact cache verification failed")
                        sd_flags.append("v639-apz.flag")
                        manifest["v642_apz"]={"tracks":packed["tracks"],"original_bytes":packed["original_bytes"],"compressed_bytes":packed["compressed_bytes"],"local_only":True}
                        print("Exact local compressed audio:",packed["tracks"],"tracks",packed["compressed_bytes"],"bytes",flush=True)
                    except (OSError,ValueError,AssertionError,KeyError,subprocess.CalledProcessError) as exc:
                        print("Optional compact audio unavailable; verified raw cache retained:",type(exc).__name__,flush=True)

        except (OSError,ValueError,AssertionError,subprocess.CalledProcessError) as exc:
            print("Optional ATRAC cache unavailable; original decoder retained:",type(exc).__name__,flush=True)
    if args.exact_textures and args.sd_layout and loose and resource and args.build_mode!="3dsx-only":
        try:
            from build_exact_bank import build as build_exact_textures
            from inspect_r4_archive import decode_block,HEADER_SIZE
            from psp_native_textures import tile,valid
            texcert=json.loads((ROOT/"tools/texture-certificate-v606.json").read_text())
            texbank=work/"native-textures-exact.bin"
            receipt=build_exact_textures(resource,texcert,texbank,decode_block,HEADER_SIZE,tile,valid)
            write_changed(texbank.with_suffix(".json"),json.dumps(receipt,indent=2).encode("utf-8"))
            sd_flags.append("v606-exact-textures.flag")
            manifest["v606_exact_textures"]=receipt
            print("Exact original local texture bank:",receipt["entries"],"entries",receipt["bytes"],"bytes",flush=True)
        except (OSError,ValueError,AssertionError,KeyError) as exc:
            print("Optional texture bank unavailable; original decoder retained:",type(exc).__name__,flush=True)
    # Optional V670 flag is appended only after the historic V451–V539
    # exact flag-count assertions and after local asset/cache planning.
    if args.native_avc_fast:
        sd_flags.append("v670-avc-native-row.flag")
        manifest["v670_avc_native_row"]=True
    if args.cache_prefetch:
        if "v639-apz.flag" in sd_flags and "v578-atrac-fast.flag" in sd_flags:
            sd_flags.append("v690-cache-prefetch.flag")
            manifest["v690_cache_prefetch"]=True
        else:
            print("Cache read-ahead withheld: certified compact audio cache unavailable; original decoder retained",flush=True)
    if args.touch_hud:
        sd_flags.append("v789-hud.flag")
        manifest["v790_touch_hud"]=True
        manifest["hud_layout_file"]="hud-layout-v789.txt"
    if args.audio_cadence:
        sd_flags.append("v819-audio-cadence.flag")
        manifest["v820_audio_cadence"]=True
    if args.packed_audio:
        sd_flags.extend(("v823-audio-search.flag","v825-packed-sad.flag"))
        manifest["v828_packed_audio"]=True
    if args.ordered_audio:
        sd_flags.append("v932-search-order.flag")
        manifest["v935_ordered_audio"]=True
        manifest["v935_order_strategy"]=3
    print("PSPR_DIAG stage=flags_prepared",flush=True)
    if sd_flags:
        flag_dir=work/(output.stem+"-sd-flags")
        flag_dir.mkdir(exist_ok=True)
        flag_values={"v365-snapshot-burst.flag":b"P"}
        if args.v451_native:
            flag_values.update({name:b"P" for name in ("v397-trans-leaf.flag","v421-sas-pitch.flag","v441-parallel-burst.flag","v445-ge-pack.flag")})
            flag_values["v450-core3-copy.flag"]=b"B"
        if args.v474_native: flag_values.update({"v474-shared-stack.flag":b"P","v473-audio-compact.flag":b"P"})
        if args.v503_native:
            flag_values.update({name:b"P" for name in ("v480-audio-pool.flag","v481-audio-retime.flag","v495-raw-vertex.flag","v497-raw-resident.flag")})
            flag_values["v450-core3-copy.flag"]=b"D"
            if args.v523_native:
                flag_values.update({"v517-single-array.flag":b"A","v522-index-compact.flag":b"F"})
                if args.v539_native: flag_values["v539-strip-bridge.flag"]=b"P"
        if "v578-atrac-fast.flag" in sd_flags: flag_values["v578-atrac-fast.flag"]=b"P"
        if "v639-apz.flag" in sd_flags: flag_values["v639-apz.flag"]=b"P"
        if "v670-avc-native-row.flag" in sd_flags: flag_values["v670-avc-native-row.flag"]=b"P"
        if "v690-cache-prefetch.flag" in sd_flags: flag_values["v690-cache-prefetch.flag"]=b"P"
        if "v606-exact-textures.flag" in sd_flags: flag_values["v606-exact-textures.flag"]=b"P"
        if args.audio_cadence: flag_values["v819-audio-cadence.flag"]=b"P"
        if args.packed_audio:
            flag_values["v823-audio-search.flag"]=b"P"
            flag_values["v825-packed-sad.flag"]=b"P"
        if args.ordered_audio: flag_values["v932-search-order.flag"]=b"P3"
        for flag in sd_flags: write_changed(flag_dir/flag,flag_values.get(flag,b""))
        if args.touch_hud: write_changed(flag_dir/"hud-layout-v789.txt",(ROOT/"tools/hud-layout-v789.txt").read_bytes())
        manifest["experimental_profile"]=True
        manifest["sd_profile_flags"]=sd_flags
        manifest["sd_profile_flags_directory"]=flag_dir.name
    if cia_output:
        manifest["cia"]=cia_output.name
        manifest["cia_sha256"]=file_hash(cia_output)
        manifest["cia_profile"]="New3DS 124MB/804MHz/L2"
        print("Private New 3DS CIA created:",cia_output)
    if args.sd_layout:
        from psp_sd_layout_v200 import assemble
        print("PSPR_DIAG stage=sd_assembly_start",flush=True)
        sd=assemble(work,output,cia_output,resource,loose,sd_flags+(["hud-layout-v789.txt"] if args.touch_hud else []),work/"native-textures.bin" if native_textures else None,work/"native-geometry.bin" if native_geometry else None,update=args.build_mode=="3dsx-only")
        manifest["sd_layout"]=sd.name;manifest["sd_update_only"]=args.build_mode=="3dsx-only"
        write_changed(output.with_suffix(".sd-layout.txt"),sd.name+"\n")
        print("Verified private SD layout:",sd,flush=True)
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
    except Exception as exc:
        frames=traceback.extract_tb(exc.__traceback__)
        safe_frames=",".join(Path(f.filename).name+":"+str(f.lineno) for f in frames[-5:])
        print("PSPR_DIAG failure_type="+type(exc).__name__+" locations="+safe_frames,flush=True)
        traceback.print_exc()
        print("Build failed:", exc, file=sys.stderr)
        sys.exit(1)
