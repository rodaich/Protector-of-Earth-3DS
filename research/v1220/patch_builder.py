"""Optional owner-original native-script recipe profile in the portable
builder; all existing default compilation and CIA/SD behavior unchanged.
Apply only to a separate development source until candidate FPS gates pass.
"""
from pathlib import Path
import sys
root=Path(sys.argv[1])
def one(s,a,b):
 assert s.count(a)==1,(a[:100],s.count(a));return s.replace(a,b,1)
p=root/'platform/3ds-ben10/main.cpp';s=p.read_text()
a='#include "psp_v59_palette.hpp"'
s=one(s,a,a+'''
#ifdef PSP_NATIVE_SCRIPT_OVERLAY
#include "psp_builder_native_script_overlay.hpp"
#endif''')
a='        write_boot_report("aot-register-complete", "Generated function registration returned.");'
s=one(s,a,a+'''
#ifdef PSP_NATIVE_SCRIPT_OVERLAY
        psp::builder_native::configure(runtime_boot_sha256,PSP_REPORT_ROOT);
#endif''')
a='            const auto presentation=present_guest(info);'
s=one(s,a,'''#ifdef PSP_NATIVE_SCRIPT_OVERLAY
            psp::builder_native::tick(guest_vblanks,v32_stop_vblank);
#endif
'''+a)
a='        write_boot_report("runtime-stopped", runtime.stop_reason().c_str(), &ge_context);'
s=one(s,a,a+'''
#ifdef PSP_NATIVE_SCRIPT_OVERLAY
        psp::builder_native::report(PSP_REPORT_ROOT);
#endif''')
p.write_text(s)
p=root/'platform/3ds-ben10/CMakeLists.txt';s=p.read_text()
a='  target_include_directories(psp_iso_launcher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")'
s=one(s,a,a+'''
  if(PSP_NATIVE_SCRIPT_OVERLAY_DIR)
    if(NOT EXISTS "${PSP_NATIVE_SCRIPT_OVERLAY_DIR}/psp_builder_native_script_overlay.hpp")
      message(FATAL_ERROR "Requested native script overlay is incomplete")
    endif()
    target_include_directories(psp_iso_launcher BEFORE PRIVATE "${PSP_NATIVE_SCRIPT_OVERLAY_DIR}")
    target_compile_definitions(psp_iso_launcher PRIVATE PSP_NATIVE_SCRIPT_OVERLAY=1)
  endif()
''')
p.write_text(s)
p=root/'tools/build_psp_aot.py';s=p.read_text()
a='    args = parser.parse_args()'
s=one(s,a,'''    parser.add_argument("--offline-native-recipe",type=Path,help="Owner-local word-free original script recipe (experimental)")
    parser.add_argument("--offline-native-packaged",action="store_true",help="Use owner-private recipe packaged with the experimental profile")
    parser.add_argument("--offline-native-variant",type=int,choices=(1202,1216,1218),default=1202)
    parser.add_argument("--enable-native-script",action="store_true",help="Enable the selected experimental native script route with an SD flag")
'''+a+'''
    if args.offline_native_packaged:
        if args.offline_native_recipe:parser.error("Choose either a packaged or an explicit owner recipe")
        args.offline_native_recipe=ROOT/"profiles"/("native-script-v"+str(args.offline_native_variant)+".recipe.json")
        if not args.offline_native_recipe.is_file():parser.error("Owner-private native script recipe is missing from this experimental portable update")
''')
a='    native_textures = None'
s=one(s,a,'''    native_overlay_dir=None
    native_overlay_manifest=None
    if args.enable_native_script and not args.offline_native_recipe:
        parser.error("--enable-native-script requires --offline-native-recipe")
    if args.offline_native_recipe:
        if not loose or resource is None or not (resource/"PSP_GAME"/"USRDIR").is_dir():
            parser.error("Native script recipe requires verified loose original PSP resources")
        import importlib.util
        spec=importlib.util.spec_from_file_location("psp_native_script_overlay",ROOT/"research/v1220/overlay.py")
        native_overlay_module=importlib.util.module_from_spec(spec);spec.loader.exec_module(native_overlay_module)
        recipe=args.offline_native_recipe.resolve(strict=True)
        native_overlay_dir=work/("native-script-"+str(args.offline_native_variant)+"-"+file_hash(recipe)[:16])
        native_overlay_manifest=native_overlay_module.prepare(args.offline_native_variant,recipe,elf,resource/"PSP_GAME"/"USRDIR",work/"resources.index",native_overlay_dir,args.build_mode=="clean")
'''+a)
a='    if args.v130_native_leaf: build_variant+="-leaf130"\n    if arm_cmake:'
s=one(s,a,'''    if args.v130_native_leaf: build_variant+="-leaf130"
    if native_overlay_dir: build_variant+="-"+native_overlay_dir.name
    if arm_cmake:''')
a='    configure_key=[str(x) for x in configure_args]'
s=one(s,a,'''    if native_overlay_dir:
        configure_args+=("-DPSP_NATIVE_SCRIPT_OVERLAY_DIR="+str(native_overlay_dir.resolve()),)
    else:
        configure_args+=("-DPSP_NATIVE_SCRIPT_OVERLAY_DIR=",)
'''+a)
a='    run_arm("--build", arm, "--target", "psp_iso_launcher_3dsx", "--parallel", args.jobs)'
s=one(s,a,'''    if native_overlay_dir:
        native_overlay_codegen=native_overlay_module.apply(arm,native_overlay_dir,elf)
        print("Original native script overlay:",native_overlay_codegen["codegen"],flush=True)
'''+a)
a='    if sd_flags:\n        flag_dir=work/(output.stem+"-sd-flags")'
s=one(s,a,'''    if native_overlay_manifest:
        manifest["native_script_overlay"]={"variant":native_overlay_manifest["variant"],"recipe_sha256":native_overlay_manifest["key"]["recipe"],"experimental":True,"physical_fps_proven":False,"enabled":bool(args.enable_native_script),"codegen":native_overlay_codegen["codegen"]}
        if args.enable_native_script:sd_flags.append(native_overlay_manifest["runtime_flag"])
'''+a)
a='        flag_values={"v365-snapshot-burst.flag":b"P"}'
s=one(s,a,a+'''
        if native_overlay_manifest and args.enable_native_script:flag_values[native_overlay_manifest["runtime_flag"]]=b"P"
''')
a='    print(f"Game: {title} | build: {version} | source: {commit}",flush=True)'
s=one(s,a,'''    if args.offline_native_recipe:version+="-SCRIPT"+str(args.offline_native_variant)
'''+a)
a='        configure_args+=("-DPSP_NATIVE_SCRIPT_OVERLAY_DIR="+str(native_overlay_dir.resolve()),)'
s=one(s,a,a[:-2]+',"-DPSP_BUILD_VERSION="+version)')
a='    output = work / (output_name(title,version,variant,commit) if args.result_file or args.revision>=42 else ("psp-aot-" + profile + ".3dsx"))'
if a in s:
 s=one(s,a,'''    if native_overlay_dir:variant+="-script"+str(args.offline_native_variant)
'''+a)
else:
 a='    output = work / (output_name(title,output_version,output_variant,commit) if args.result_file or args.revision>=42 else ("psp-aot-" + profile + ".3dsx"))'
 s=one(s,a,'''    if native_overlay_dir:
        output_version+="-SCRIPT"+str(args.offline_native_variant)
        output_variant+="-script"+str(args.offline_native_variant)
'''+a)
p.write_text(s)
