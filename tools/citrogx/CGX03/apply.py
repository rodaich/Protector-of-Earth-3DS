#!/usr/bin/env python3
"""Exact CitroGX material/effect packet writer. Independent opt-in, no changed game state."""
import argparse,shutil
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('source',type=Path);a=p.parse_args();platform=a.source.resolve()/'platform/3ds-ben10';here=Path(__file__).resolve().parent
mf=platform/'main.cpp';cm=platform/'CMakeLists.txt'
def patch(p,pairs):
 b=p.read_bytes();s=b.decode().replace('\r\n','\n');nl='\r\n' if b'\r\n' in b else '\n'
 for a,b in pairs:
  assert s.count(a)==1,(str(p),a,s.count(a));s=s.replace(a,b)
 return s.replace('\n',nl).encode()
main=patch(mf,[('int main() {','#ifdef PSP_CGX03\n#include "cgx03/cgx_effect_runtime.hpp"\n#endif\nint main() {'),('    reset_boot_report();','''    reset_boot_report();
#ifdef PSP_CGX03
    unsigned cgx03_mode=0;
    if(auto* f=std::fopen(PSP_REPORT_ROOT "/cgx03-effect.flag","rb")){
        const int c=std::fgetc(f);std::fclose(f);cgx03_mode=c=='A'?1u:c=='P'?2u:0u;
    }
    cgx03::configure(cgx03_mode);
    write_boot_report("cgx03-mode",("mode="+std::to_string(cgx03_mode)).c_str());
#endif'''),('        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);','''#ifdef PSP_CGX03
        {const auto s=cgx03::stats();const auto text="mode="+std::to_string(cgx03_mode)+" admitted="+std::to_string(s.admitted)+" failed="+std::to_string(s.failed);
        write_boot_report("cgx03-proof",text.c_str(),&ge_context);}
#endif
        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);''')])
cmake=patch(cm,[('option(PSP_BUILD_GENERIC_ISO_LAUNCHER','option(PSP_CGX03 "Experimental pinned CitroGX material/effect packet writer" OFF)\noption(PSP_BUILD_GENERIC_ISO_LAUNCHER'),('  ctr_create_3dsx(psp_iso_launcher SMDH','''  if(PSP_CGX03)
    set(_cgx03_lib "$ENV{DEVKITPRO}/libctru/lib/libcitro3d.a")
    if(NOT EXISTS "${_cgx03_lib}")
      message(FATAL_ERROR "CGX03 requires the audited Citro3D static library")
    endif()
    file(SHA256 "${_cgx03_lib}" _cgx03_sha)
    if(NOT _cgx03_sha STREQUAL "3f34eff859c1f1e60ebe597b6df9cf5e5e74563d9e64ca01a7b3292fde63016a")
      message(FATAL_ERROR "CGX03 refuses unreviewed Citro3D ABI; disable PSP_CGX03")
    endif()
    target_sources(psp_iso_launcher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/cgx03/cgx_effect_runtime.cpp")
    set_property(SOURCE main.cpp APPEND PROPERTY COMPILE_DEFINITIONS PSP_CGX03=1)
    target_link_options(psp_iso_launcher PRIVATE -Wl,--wrap=C3Di_EffectBind)
  endif()
  ctr_create_3dsx(psp_iso_launcher SMDH''')])
if (platform/'cgx03').exists():raise SystemExit('already applied or conflicting')
for path,data in ((mf,main),(cm,cmake)):path.write_bytes(data)
for name in ('cgx_effect_packet.hpp','cgx_effect_runtime.hpp','cgx_effect_runtime.cpp','vendor/words.hpp','vendor/CitroGX-LICENSE','vendor/citro3d_internal.h','vendor/Citro3D-LICENSE'):
 d=platform/'cgx03'/name;d.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(here/name,d)
print('CGX03 optional exact material packets; disabled by default')
