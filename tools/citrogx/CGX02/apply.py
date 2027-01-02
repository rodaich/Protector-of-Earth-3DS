#!/usr/bin/env python3
"""Exact CitroGX draw-tail writer. Independent opt-in, no changed game state."""
import argparse,shutil
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('source',type=Path);a=p.parse_args();platform=a.source.resolve()/'platform/3ds-ben10';here=Path(__file__).resolve().parent
mf=platform/'main.cpp';cm=platform/'CMakeLists.txt'
def patch(p,pairs):
 b=p.read_bytes();s=b.decode().replace('\r\n','\n');nl='\r\n' if b'\r\n' in b else '\n'
 for a,b in pairs:
  assert s.count(a)==1,(str(p),a,s.count(a));s=s.replace(a,b)
 return s.replace('\n',nl).encode()
main=patch(mf,[('int main() {','#ifdef PSP_CGX02\n#include "cgx02/cgx_draw_runtime.hpp"\n#endif\nint main() {'),('    reset_boot_report();','''    reset_boot_report();
#ifdef PSP_CGX02
    unsigned cgx02_mode=0;
    if(auto* f=std::fopen(PSP_REPORT_ROOT "/cgx02-tail.flag","rb")){
        const int c=std::fgetc(f);std::fclose(f);cgx02_mode=c=='A'?1u:c=='P'?2u:0u;
    }
    cgx02::configure(cgx02_mode);
    write_boot_report("cgx02-mode",("mode="+std::to_string(cgx02_mode)).c_str());
#endif'''),('        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);','''#ifdef PSP_CGX02
        {const auto s=cgx02::stats();const auto text="mode="+std::to_string(cgx02_mode)+" arrays="+std::to_string(s.arrays)+" elements="+std::to_string(s.elements)+" failed="+std::to_string(s.failed);
        write_boot_report("cgx02-proof",text.c_str(),&ge_context);}
#endif
        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);''')])
cmake=patch(cm,[('option(PSP_BUILD_GENERIC_ISO_LAUNCHER','option(PSP_CGX02 "Experimental pinned CitroGX complete draw packet writer" OFF)\noption(PSP_BUILD_GENERIC_ISO_LAUNCHER'),('  ctr_create_3dsx(psp_iso_launcher SMDH','''  if(PSP_CGX02)
    set(_cgx02_lib "$ENV{DEVKITPRO}/libctru/lib/libcitro3d.a")
    if(NOT EXISTS "${_cgx02_lib}")
      message(FATAL_ERROR "CGX02 requires the audited Citro3D static library")
    endif()
    file(SHA256 "${_cgx02_lib}" _cgx02_sha)
    if(NOT _cgx02_sha STREQUAL "3f34eff859c1f1e60ebe597b6df9cf5e5e74563d9e64ca01a7b3292fde63016a")
      message(FATAL_ERROR "CGX02 refuses unreviewed Citro3D ABI; disable PSP_CGX02")
    endif()
    target_sources(psp_iso_launcher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/cgx02/cgx_draw_runtime.cpp")
    set_property(SOURCE main.cpp APPEND PROPERTY COMPILE_DEFINITIONS PSP_CGX02=1)
    target_link_options(psp_iso_launcher PRIVATE -Wl,--wrap=C3D_DrawArrays -Wl,--wrap=C3D_DrawElements)
  endif()
  ctr_create_3dsx(psp_iso_launcher SMDH''')])
if (platform/'cgx02').exists():raise SystemExit('already applied or conflicting')
for path,data in ((mf,main),(cm,cmake)):path.write_bytes(data)
for name in ('cgx_draw_packet.hpp','cgx_draw_runtime.hpp','cgx_draw_runtime.cpp','vendor/words.hpp','vendor/CitroGX-LICENSE','vendor/citro3d_internal.h','vendor/Citro3D-LICENSE'):
 d=platform/'cgx02'/name;d.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(here/name,d)
print('CGX02 optional exact whole draw tails; disabled by default')
