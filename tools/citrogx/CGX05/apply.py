#!/usr/bin/env python3
"""Generic source-only CGX05 GPU/CPU budget telemetry, disabled by default."""
from pathlib import Path
import shutil,sys
p=Path(sys.argv[1]).resolve()/'platform/3ds-ben10';src=Path(__file__).resolve().parent
cm=p/'CMakeLists.txt';main=p/'main.cpp'
def patch(path,pairs):
    data=path.read_bytes();s=data.decode().replace('\r\n','\n');nl='\r\n' if b'\r\n' in data else '\n'
    for a,b in pairs:
        if s.count(a)!=1:raise SystemExit('CGX05 incompatible anchor '+str(path)+' '+a[:90])
        s=s.replace(a,b,1)
    return s.replace('\n',nl).encode()
c=patch(cm,[('  option(PSP_GE_V31','  option(PSP_CGX05 "Opt-in graphics queue and CPU budget diagnostic" OFF)\n  option(PSP_GE_V31'),('  if(PSP_GE_V32 AND (NOT PSP_GE_V31 OR NOT PSP_GE_V30))','  if(PSP_CGX05 AND (NOT PSP_GE_V31 OR NOT PSP_GE_V30))\n    message(FATAL_ERROR \"CGX05 requires the native V31 renderer\")\n  endif()\n  if(PSP_GE_V32 AND (NOT PSP_GE_V31 OR NOT PSP_GE_V30))'),('      target_sources(psp_iso_launcher PRIVATE "${_v31_dir}/gpu_renderer.cpp")','''      if(PSP_CGX05)
        execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/cgx05/patch_gpu.py" "${_v31_dir}/gpu_renderer.cpp" "${_v31_dir}/gpu_renderer.hpp" RESULT_VARIABLE _cgx05_rc)
        if(NOT _cgx05_rc EQUAL 0)
          message(FATAL_ERROR "CGX05 renderer patch failed; disable PSP_CGX05")
        endif()
        target_include_directories(psp_iso_launcher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
        set_property(SOURCE main.cpp APPEND PROPERTY COMPILE_DEFINITIONS PSP_CGX05=1)
      endif()
      target_sources(psp_iso_launcher PRIVATE "${_v31_dir}/gpu_renderer.cpp")''')]);m=patch(main,[('            write_boot_report("v30-direct-gpu-summary",details.c_str());','''            write_boot_report("v30-direct-gpu-summary",details.c_str());
#ifdef PSP_CGX05
            if(gpu30->cgx05_enabled())write_boot_report("cgx05-submission-budget",gpu30->cgx05_report().c_str());
#endif''')])
if (p/'cgx05').exists():raise SystemExit('CGX05 already installed')
(p/'cgx05').mkdir();
for f in ['cgx_budget.hpp','patch_gpu.py']:shutil.copy2(src/f,p/'cgx05'/f)
cm.write_bytes(c);main.write_bytes(m)
print('CGX05 instrumentation installed; runtime flag absent = off; no rendering changes')
