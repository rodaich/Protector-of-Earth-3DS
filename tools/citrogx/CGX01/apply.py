#!/usr/bin/env python3
"""Opt-in CitroGX command writer, preserve exact original PSP renderer path."""
from pathlib import Path
import argparse,shutil
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('--runtime-only',action='store_true',help='Patch only CMake/main for a direct CMake test checkout');a=p.parse_args();source=a.source.resolve();here=Path(__file__).resolve().parent
platform=source/'platform/3ds-ben10';mf=platform/'main.cpp';cm=platform/'CMakeLists.txt';builder=source/'tools/build_psp_aot.py'
def patch(path,edits):
 b=path.read_bytes();nl='\r\n' if b'\r\n' in b else '\n';s=b.decode().replace('\r\n','\n')
 for needle,new in edits:
  assert s.count(needle)==1,(str(path),needle,s.count(needle));s=s.replace(needle,new,1)
 return s.replace('\n',nl).encode()
# Prepare all modifications before touching the target.
newmain=patch(mf,[('int main() {','#ifdef PSP_CGX01\n#include "cgx01/cgx_runtime.hpp"\n#endif\nint main() {'),('    reset_boot_report();','''    reset_boot_report();
#ifdef PSP_CGX01
    unsigned cgx01_mode=0;
    if(auto* f=std::fopen(PSP_REPORT_ROOT "/cgx01-direct.flag","rb")){
        const int c=std::fgetc(f);std::fclose(f);
        cgx01_mode=c=='A'?1u:c=='P'?2u:0u;
    }
    cgx01::configure(cgx01_mode);
    write_boot_report("cgx01-mode",("mode="+std::to_string(cgx01_mode)).c_str());
#endif'''),('        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);','''#ifdef PSP_CGX01
        {const auto s=cgx01::stats();
        const auto msg="mode="+std::to_string(cgx01_mode)+" admitted="+std::to_string(s.admitted)+" refused="+std::to_string(s.refused)+" failed="+std::to_string(s.failed);
        write_boot_report("cgx01-proof",msg.c_str(),&ge_context);}
#endif
        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);''')])
newcm=patch(cm,[('option(PSP_BUILD_GENERIC_ISO_LAUNCHER', 'option(PSP_CGX01 "Experimental exact CitroGX native command writer (runtime flag gated)" OFF)\noption(PSP_BUILD_GENERIC_ISO_LAUNCHER'),('  ctr_create_3dsx(psp_iso_launcher SMDH', '''  if(PSP_CGX01)
    target_sources(psp_iso_launcher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/cgx01/cgx_runtime.cpp")
    target_compile_definitions(psp_iso_launcher PRIVATE PSP_CGX01=1)
    target_link_options(psp_iso_launcher PRIVATE -Wl,--wrap=GPUCMD_Add)
  endif()
  ctr_create_3dsx(psp_iso_launcher SMDH''')])
newbuilder=None if a.runtime_only else patch(builder,[('    args = parser.parse_args()','    parser.add_argument("--citrogx-experimental",action="store_true",help="Experimental CitroGX native command writer; use cgx01-direct.flag only for A/B validation")\n    args = parser.parse_args()'),('    if arm_cmake:\n        # Windows-native GNU binutils', '    if args.citrogx_experimental: build_variant+=\"-cgx01\"\n    if arm_cmake:\n        # Windows-native GNU binutils'),('        arm = work / (\"arm-\" + build_variant)','        arm = work / ((\"arm-cgx01-\" + hashlib.sha256(build_variant.encode()).hexdigest()[:16]) if args.citrogx_experimental else (\"arm-\" + build_variant))'),('    configure_key=[str(x) for x in configure_args]','    configure_args+=("-DPSP_CGX01="+("ON" if args.citrogx_experimental else "OFF"),)\n    configure_key=[str(x) for x in configure_args]'),('    if args.quick_build: variant+="-quick"','    if args.citrogx_experimental: variant+="-cgx01-experimental"\n    if args.quick_build: variant+="-quick"')])
if (platform/'cgx01').exists():raise SystemExit('already applied or conflicting directory')
for path,data in ((mf,newmain),(cm,newcm),(builder,newbuilder)):
 if data is not None:path.write_bytes(data)
for name in ('cgx_bridge.hpp','cgx_runtime.hpp','cgx_runtime.cpp','vendor/words.hpp','vendor/LICENSE'):
 dst=platform/'cgx01'/name;dst.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(here/name,dst)
print('CGX01 applied: compile opt-in, runtime defaults to original')
