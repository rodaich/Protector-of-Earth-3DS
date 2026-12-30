#!/usr/bin/env python3
"""Opt-in cold AOT size optimization. Keep measured hot units' full options."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('cmake',type=Path);p.add_argument('output',type=Path)
a=p.parse_args()
s=a.cmake.read_text()
needle='set(BEN10_AOT_OPT "-Os -fno-gcse -fno-schedule-insns -fno-schedule-insns2" CACHE STRING "AOT optimization flags")'
assert s.count(needle)==1
s=s.replace(needle,needle+'''
set(BEN10_AOT_COLD_OPT "" CACHE STRING "Optional flags appended only to cold AOT units")
set(BEN10_AOT_EXTRA_HOT "" CACHE STRING "Additional measured hot generated filenames, semicolon separated")
''')
needle='    if(PSP_V404_UNIT31_SCHEDULE)'
assert s.count(needle)==1
s=s.replace(needle,'''    if(NOT BEN10_AOT_COLD_OPT STREQUAL "")
      if(NOT PSP_GE_V24 OR NOT PSP_HOT_AOT_UNITS)
        message(FATAL_ERROR "Cold AOT optimization requires a measured hot unit profile")
      endif()
      separate_arguments(_cold1165 NATIVE_COMMAND "${BEN10_AOT_COLD_OPT}")
      set(_hot1165 ${PSP_HOT_AOT_UNITS} ${BEN10_AOT_EXTRA_HOT})
      foreach(_hot_source1165 IN LISTS _hot60)
        get_filename_component(_hot_name1165 "${_hot_source1165}" NAME)
        list(APPEND _hot1165 "${_hot_name1165}")
      endforeach()
      list(REMOVE_DUPLICATES _hot1165)
      set(_cold_count1165 0)
      foreach(_src1165 IN LISTS BEN10_AOT_SOURCES)
        get_filename_component(_name1165 "${_src1165}" NAME)
        if(_name1165 MATCHES "^generated_unit_[0-9]+[.]cpp$" AND NOT _name1165 IN_LIST _hot1165)
          set_property(SOURCE "${_src1165}" APPEND PROPERTY COMPILE_OPTIONS ${_cold1165})
          math(EXPR _cold_count1165 "${_cold_count1165}+1")
          message(STATUS "V1165 compact cold AOT: ${_name1165}")
        endif()
      endforeach()
      if(_cold_count1165 EQUAL 0)
        message(FATAL_ERROR "No cold units selected; review the profile")
      endif()
      message(STATUS "V1165 compacted ${_cold_count1165} units; measured hot flags unchanged")
    endif()
'''+needle)
a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(s)
