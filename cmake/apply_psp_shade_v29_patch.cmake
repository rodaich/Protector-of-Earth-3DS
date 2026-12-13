set(_src "${BEN10_P3P3DS_ROOT}/core/src/ge/software_renderer.cpp")
configure_file("${BEN10_ROOT}/runtime/ben10/psp_shade_v29.hpp"
 "${BEN10_P3P3DS_ROOT}/core/src/ge/psp_shade_v29.hpp" COPYONLY)
file(READ "${_src}" _src_text)
if(NOT _src_text MATCHES "PSP_V29_SHADE_SHORTCUT")
  set(_old [=[    const auto func = c.r(0xC9);
    const bool use_alpha = (func & 0x100u) != 0u;]=])
  set(_new [=[    const auto func = c.r(0xC9);
#ifdef PSP_GE_V29
    // PSP_V29_SHADE_SHORTCUT: exact REPLACE and white MODULATE.
    ben10::v29::Color fast_out{};
    if(ben10::v29::enabled && ben10::v29::shade_shortcut(func,color,texel,fast_out))return fast_out;
#endif
    const bool use_alpha = (func & 0x100u) != 0u;]=])
  string(FIND "${_src_text}" "${_old}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "V29 shader patch drift")
  endif()
  string(REPLACE "${_old}" "${_new}" _src_text "${_src_text}")
  string(REPLACE "#include \"psp_raster_v27.hpp\"" "#include \"psp_raster_v27.hpp\"\n#include \"psp_shade_v29.hpp\"" _src_text "${_src_text}")
  file(WRITE "${_src}" "${_src_text}")
endif()
