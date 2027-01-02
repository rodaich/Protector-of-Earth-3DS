#!/usr/bin/env python3
"""Exact CitroGX bounded CitroGX differential material packet writer. Independent opt-in, no changed game state."""
import argparse,shutil
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('source',type=Path);a=p.parse_args();platform=a.source.resolve()/'platform/3ds-ben10';here=Path(__file__).resolve().parent
mf=platform/'main.cpp';cm=platform/'CMakeLists.txt'
def patch(p,pairs):
 b=p.read_bytes();s=b.decode().replace('\r\n','\n');nl='\r\n' if b'\r\n' in b else '\n'
 for a,b in pairs:
  assert s.count(a)==1,(str(p),a,s.count(a));s=s.replace(a,b)
 return s.replace('\n',nl).encode()
main=patch(mf,[('int main() {','#ifdef PSP_CGX04\n#include "cgx04/cgx_state_runtime.hpp"\n#endif\nint main() {'),('    reset_boot_report();','''    reset_boot_report();
#ifdef PSP_CGX04
    unsigned cgx04_mode=0;
    if(auto* f=std::fopen(PSP_REPORT_ROOT "/cgx04-delta.flag","rb")){
        const int c=std::fgetc(f);std::fclose(f);cgx04_mode=c=='A'?1u:c=='P'?2u:0u;
    }
    cgx04::configure(cgx04_mode);
    write_boot_report("cgx04-mode",("mode="+std::to_string(cgx04_mode)).c_str());
#endif'''),('        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);','''#ifdef PSP_CGX04
        {const auto s=cgx04::stats();const auto text="mode="+std::to_string(cgx04_mode)+" calls="+std::to_string(s.calls)+" eligible="+std::to_string(s.eligible)+" omitted_words="+std::to_string(s.omitted_words)+" failed="+std::to_string(s.failed);
        write_boot_report("cgx04-proof",text.c_str(),&ge_context);}
#endif
        write_boot_report("audio-summary", audio_summary.c_str(), &ge_context);''')])
cmake=patch(cm,[('option(PSP_BUILD_GENERIC_ISO_LAUNCHER','option(PSP_CGX04 "Experimental pinned CitroGX bounded CitroGX differential material packet writer" OFF)\noption(PSP_BUILD_GENERIC_ISO_LAUNCHER'),('  ctr_create_3dsx(psp_iso_launcher SMDH','''  if(PSP_CGX04)
    if(PSP_CGX03)
      message(FATAL_ERROR "CGX04 requires PSP_CGX03=OFF (one effect wrapper)")
    endif()
    set(_cgx04_lib "$ENV{DEVKITPRO}/libctru/lib/libcitro3d.a")
    if(NOT EXISTS "${_cgx04_lib}")
      message(FATAL_ERROR "CGX04 requires the audited Citro3D static library")
    endif()
    file(SHA256 "${_cgx04_lib}" _cgx04_sha)
    if(NOT _cgx04_sha STREQUAL "3f34eff859c1f1e60ebe597b6df9cf5e5e74563d9e64ca01a7b3292fde63016a")
      message(FATAL_ERROR "CGX04 refuses unreviewed Citro3D ABI; disable PSP_CGX04")
    endif()
    target_sources(psp_iso_launcher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/cgx04/cgx_state_runtime.cpp")
    set_property(SOURCE main.cpp APPEND PROPERTY COMPILE_DEFINITIONS PSP_CGX04=1)
    target_link_options(psp_iso_launcher PRIVATE -Wl,--wrap=C3Di_EffectBind -Wl,--wrap=C3D_FrameBegin -Wl,--wrap=C3D_FrameEnd -Wl,--wrap=C3D_FrameDrawOn -Wl,--wrap=C3Di_SplitFrame)
  endif()
  ctr_create_3dsx(psp_iso_launcher SMDH''')])
if (platform/'cgx04').exists():raise SystemExit('already applied or conflicting')
for path,data in ((mf,main),(cm,cmake)):path.write_bytes(data)
for name in ('cgx_effect_packet.hpp','cgx_state_cache.hpp','cgx_state_runtime.hpp','cgx_state_runtime.cpp','vendor/words.hpp','vendor/CitroGX-LICENSE','vendor/citro3d_internal.h','vendor/Citro3D-LICENSE'):
 d=platform/'cgx04'/name;d.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(here/name,d)
print('CGX04 optional bounded differential material packets; disabled by default')
