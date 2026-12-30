#!/usr/bin/env python3
"""Opt-in actual ARM11 branch profiling for current measured hot units."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
a=p.parse_args()
def one(s,x,y):
 assert s.count(x)==1,x
 return s.replace(x,y,1)
h=(a.source/'runtime/ben10/psp_pgo_dump_v705.hpp').read_text()
h=h.replace('psp::v705','psp::v1167').replace('ben10_gcov_info','ben10_gcov_info1167')
h=one(h,'    constexpr const char* units[]={"generated_unit_0031.gcda","generated_unit_0049.gcda"};\n    const auto n=std::strlen(s);\n    for(auto u:units){const auto k=std::strlen(u);if(n>=k&&!std::memcmp(s+n-k,u,k))return true;}\n    return false;', '''    // The exact configured target set is checked by the builder on export.
    // Only generated-unit basenames, never arbitrary filesystem paths.
    constexpr const char prefix[]="generated_unit_";constexpr const char suffix[]=".gcda";
    const auto n=std::strlen(s),len=sizeof(prefix)-1+4+sizeof(suffix)-1;
    if(n<len)return false;const char* tail=s+n-len;
    if(std::memcmp(tail,prefix,sizeof(prefix)-1)||std::strcmp(tail+sizeof(prefix)-1+4,suffix))return false;
    for(unsigned i=0;i<4;++i)if(tail[sizeof(prefix)-1+i]<'0'||tail[sizeof(prefix)-1+i]>'9')return false;
    return true;''')
mrel='platform/3ds-ben10/main.cpp';m=(a.source/mrel).read_text()
m=one(m,'#ifdef PSP_V705_PGO_GEN\n#include "psp_pgo_dump_v705.hpp"\n#endif','#ifdef PSP_V705_PGO_GEN\n#include "psp_pgo_dump_v705.hpp"\n#endif\n#ifdef PSP_V1167_PGO_GEN\n#include "psp_pgo_dump_v1167.hpp"\n#endif')
needle='#ifdef PSP_V705_PGO_USE\n        write_boot_report("v705-pgo-use","Exact current units31/49 trained on original open route");\n#endif'
m=one(m,needle,needle+'''
#ifdef PSP_V1167_PGO_GEN
        if(runtime_boot_sha256=="054be091039b35e2418dcbf767aab1a5b4ed755d286b2184c7c7d016f0398cee"&&guest_vblanks==14400u&&v32_stop_vblank==14400u){
            const auto p=psp::v1167::export_all(PSP_REPORT_ROOT "/v1167-pgo");
            write_boot_report("v1167-pgo-export",("files="+std::to_string(p.files)+" failed="+std::to_string(p.failed)+" bytes="+std::to_string(p.bytes)).c_str());
        }
#endif
#ifdef PSP_V1167_PGO_USE
        write_boot_report("v1167-pgo-use","Actual ARM original route trained, no instrumentation");
#endif
''')
crel='platform/3ds-ben10/CMakeLists.txt';c=(a.source/crel).read_text()
needle='set(BEN10_AOT_OPT "-Os -fno-gcse -fno-schedule-insns -fno-schedule-insns2" CACHE STRING "AOT optimization flags")'
c=one(c,needle,needle+'''
set(PSP_V1167_PGO "" CACHE STRING "Experimental measured ARM PGO GEN/BRANCH/USE")
set(PSP_V1167_PGO_UNITS "0016;0017;0024;0031;0049;0054" CACHE STRING "Measured AOT units, exact four digits")
''')
needle='    if(PSP_V705_PGO)\n      include("${BEN10_ROOT}/cmake/v705_pgo.cmake")\n    endif()'
c=one(c,needle,needle+'''
    if(PSP_V1167_PGO)
      if(PSP_V705_PGO OR PSP_V405_PGO OR PSP_V292_PGO)
        message(FATAL_ERROR "V1167 must not combine other profiling modes")
      endif()
      if(NOT PSP_V1167_PGO MATCHES "^(GEN|BRANCH|USE)$")
        message(FATAL_ERROR "V1167 requires GEN/BRANCH/USE")
      endif()
      set(_v1167_matches 0)
      foreach(n IN LISTS PSP_V1167_PGO_UNITS)
        if(NOT n MATCHES "^[0-9][0-9][0-9][0-9]$")
          message(FATAL_ERROR "Invalid V1167 unit ${n}")
        endif()
        set(_v1167_count 0)
        foreach(src IN LISTS BEN10_AOT_SOURCES)
          get_filename_component(name "${src}" NAME)
          if(name STREQUAL "generated_unit_${n}.cpp")
            math(EXPR _v1167_count "${_v1167_count}+1")
            if(PSP_V1167_PGO STREQUAL "GEN")
              set_property(SOURCE "${src}" APPEND PROPERTY COMPILE_OPTIONS -fprofile-generate=v1167-pgo "-fprofile-prefix-path=${CMAKE_CURRENT_BINARY_DIR}" -fprofile-info-section=ben10_gcov_info1167 -fprofile-update=single)
            else()
              file(GLOB counts "${CMAKE_CURRENT_BINARY_DIR}/v1167-pgo/*generated_unit_${n}.gcda")
              list(LENGTH counts k)
              if(NOT k EQUAL 1)
                message(FATAL_ERROR "V1167 exact single profile for unit ${n} missing")
              endif()
              if(PSP_V1167_PGO STREQUAL "BRANCH")
                set_property(SOURCE "${src}" APPEND PROPERTY COMPILE_OPTIONS -fbranch-probabilities -fprofile-dir=v1167-pgo "-fprofile-prefix-path=${CMAKE_CURRENT_BINARY_DIR}")
              else()
                set_property(SOURCE "${src}" APPEND PROPERTY COMPILE_OPTIONS -fprofile-use=v1167-pgo -fprofile-partial-training "-fprofile-prefix-path=${CMAKE_CURRENT_BINARY_DIR}")
              endif()
              set_property(SOURCE "${src}" APPEND PROPERTY COMPILE_OPTIONS -Wno-error=missing-profile -Werror=coverage-mismatch -fno-fast-math -ffp-contract=off -fno-lto)
            endif()
          endif()
        endforeach()
        if(NOT _v1167_count EQUAL 1)
          message(FATAL_ERROR "V1167 expected one exact compile unit ${n}")
        endif()
        math(EXPR _v1167_matches "${_v1167_matches}+1")
      endforeach()
      if(PSP_V1167_PGO STREQUAL "GEN")
        set_property(SOURCE main.cpp APPEND PROPERTY COMPILE_DEFINITIONS PSP_V1167_PGO_GEN=1)
        target_link_libraries(psp_iso_launcher PRIVATE gcov)
      else()
        set_property(SOURCE main.cpp APPEND PROPERTY COMPILE_DEFINITIONS PSP_V1167_PGO_USE=1)
      endif()
      message(STATUS "V1167 actual measured hot-unit PGO ${PSP_V1167_PGO}, ${_v1167_matches} units")
    endif()
''')
for rel,body in [('runtime/ben10/psp_pgo_dump_v1167.hpp',h),(mrel,m),(crel,c)]:
 out=a.output/rel;out.parent.mkdir(parents=True,exist_ok=True);out.write_text(body)
print('V1167 generic actual ARM PGO overlay staged. Build/training/exact checks pending.')
