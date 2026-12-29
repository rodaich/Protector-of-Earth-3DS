"""Install dual host recompiler and supplemental native linker.
Do not combine with the older direct full-code apply.py.
"""
import pathlib,sys,shutil
base=pathlib.Path(sys.argv[1]);h=pathlib.Path(__file__).parent
def once(s,x,y):
 assert s.count(x)==1,(x[:100],s.count(x));return s.replace(x,y)
for src,dst in [('patch_gap_seed.py','tools/v1016_patch_gap_seed.py'),('supplement.py','tools/v1016_supplement.py'),('v1016_supplement.cmake','cmake/v1016_supplement.cmake')]:shutil.copyfile(h/src,base/dst)
p=base/'CMakeLists.txt';s=p.read_text();a='add_subdirectory(third_party/P3P3DS/recomp/PSPRecomp PSPRecomp)'
s=once(s,a,'''option(PSP_V1016_FULL_CODE "Build dual baseline and complete CFG analysis tools" OFF)
if(PSP_V1016_FULL_CODE)
 find_package(Python3 REQUIRED COMPONENTS Interpreter)
 execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/v1016_patch_gap_seed.py"
 "${CMAKE_CURRENT_SOURCE_DIR}/third_party/P3P3DS/recomp/PSPRecomp/src/program_analysis.cpp" RESULT_VARIABLE v1016_rc)
 if(NOT v1016_rc EQUAL 0)
  message(FATAL_ERROR "V1016 exact host analysis patch refused")
 endif()
endif()
'''+a+'''
if(PSP_V1016_FULL_CODE)
 # The normal core and baseline codegen remain unchanged, with gap mode off.
 # This second executable supplies the replacement analysis TU only.
 add_executable(psp_recomp_full
  third_party/P3P3DS/recomp/PSPRecomp/tools/codegen_main.cpp
  third_party/P3P3DS/recomp/PSPRecomp/src/program_analysis.cpp)
 target_compile_features(psp_recomp_full PRIVATE cxx_std_20)
 target_compile_definitions(psp_recomp_full PRIVATE PSPRECOMP_V1016_CLOSED_GAPS=1)
 target_link_libraries(psp_recomp_full PRIVATE psprecomp_core)
endif()
''');p.write_text(s)
p=base/'tools/build_psp_aot.py';s=p.read_text();a='    args = parser.parse_args()'
s=once(s,a,'    parser.add_argument("--v1016-full-code",action="store_true",help="Experimental supplementary complete PSP code discovery preserving original AOT IDs")\n'+a)
a='    if args.recompiler:\n        recompiler = args.recompiler.resolve(strict=True)'
s=once(s,a,'''    if args.recompiler and args.v1016_full_code:
        parser.error("--v1016-full-code requires both locally matched recompilers")
'''+a)
a='            "-DBEN10_BUILD_PSPRECOMP_TESTS=OFF")'
s=once(s,a,'            "-DBEN10_BUILD_PSPRECOMP_TESTS=OFF",\n            "-DPSP_V1016_FULL_CODE="+("ON" if args.v1016_full_code else "OFF"))')
a='    pair_dir=None'
s=once(s,a,'''    full_reference=None
    old_reference=None
    if args.v1016_full_code:
        if args.v91_group_words:
            parser.error("--v1016-full-code needs equivalent ungrouped original reference emission")
        run("cmake","--build",host,"--config","Release","--target","psp_recomp_full","--parallel",args.jobs)
        matches=[p for p in host.rglob("psp_recomp_full*") if p.is_file() and p.name in ("psp_recomp_full","psp_recomp_full.exe")]
        if len(matches)!=1:raise ValueError("Expected one supplemental recompiler")
        full_work=work/"v1016-full"
        full_work.mkdir(exist_ok=True)
        full=full_work/"generated"
        full_key=dict(aot_key,generator=file_hash(matches[0]),full_code=True)
        def generate_full(stage):
            run(matches[0],elf,"--auto",stage,BASE,str(unit_span),*production_options)
        generate_cached(full,full_key,generate_full,args.build_mode=="clean")
        from psp_direct_ref_v153 import rewrite
        full_reference=full_work/"v153"
        old_reference=full_work/"old-v153"
        # Both regular 16 KiB reference corpora before the optional V174
        # production pair merge. Only added units are changed in final source.
        for original_ref,refdir in [(generated,old_reference),(full,full_reference)]:
            refdir.mkdir(exist_ok=True)
            actual={p.name for p in original_ref.glob("generated_unit_*.cpp")}
            for p in refdir.glob("generated_unit_*.cpp"):
                if p.name not in actual:p.unlink()
            for p in original_ref.glob("generated_unit_*.cpp"):
                text,_=rewrite(p.read_text())
                write_changed(refdir/p.name,text.encode())
'''+a)
a='    config_marker=arm/"pspr-config.json"'
s=once(s,a,'''    configure_args+=("-DPSP_V1016_SUPPLEMENT="+("ON" if full_reference else "OFF"),)
    if full_reference:configure_args+=("-DPSP_V1016_FULL_REFERENCE="+str(full_reference),"-DPSP_V1016_OLD_REFERENCE="+str(old_reference))
'''+a)
a='    if args.quick_build: variant+="-quick"'
s=once(s,a,'    if args.v1016_full_code: variant+="-full-code-v1016"\n'+a)
a='    # Do not write opt-in flags directly into the shared resource directory.'
s=once(s,a,'''    if full_reference:
        manifest["v1016_full_code"]=json.loads((arm/"v1016-supplement/proof.json").read_text())
        manifest["experimental_profile"]=True
'''+a);p.write_text(s)
p=base/'platform/3ds-ben10/CMakeLists.txt';s=p.read_text();a='    target_sources(psp_iso_launcher PRIVATE ${BEN10_AOT_SOURCES})'
s=once(s,a,'''    if(PSP_V1016_SUPPLEMENT)
      if(NOT PSP_V153_DIRECT_REF)
        message(FATAL_ERROR "V1016 needs matching original direct-ref AOT reference")
      endif()
      include("${BEN10_ROOT}/cmake/v1016_supplement.cmake")
    endif()
'''+a)
a='        if(_profile_unit IN_LIST BEN10_AOT_SOURCES)'
s=once(s,a,'''        if(PSP_V1016_SUPPLEMENT)
          v1016_remap("${_profile_unit}" _profile_unit)
        endif()
'''+a);p.write_text(s)
