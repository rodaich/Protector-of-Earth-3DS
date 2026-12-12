# Exact shortcuts for common texture combine modes, retaining original alpha.
set(_src "${BEN10_P3P3DS_ROOT}/core/src/ge/software_renderer.cpp")
file(READ "${_src}" _v20)
if(NOT _v20 MATCHES "PSP_GE_V20_SHADE")
  configure_file("${BEN10_ROOT}/runtime/ben10/psp_ge_texture_v20.hpp"
                 "${BEN10_P3P3DS_ROOT}/core/src/ge/psp_ge_texture_v20.hpp" COPYONLY)
  string(REPLACE "#include \"psp_raster_v7.hpp\"" "#include \"psp_raster_v7.hpp\"\n#include \"psp_ge_texture_v20.hpp\"" _v20 "${_v20}")
  set(_old [=[    const bool use_alpha = (func & 0x100u) != 0u;
    const auto env = unpack32(c.r(0xCA));]=])
  set(_new [=[    const bool use_alpha = (func & 0x100u) != 0u;
#ifdef PSP_GE_V20
    // PSP_GE_V20_SHADE: exact, no approximations or guest memory caching.
    std::array<std::uint8_t,4> fast{};
    if(ben10::ge_v20::shade_common(func,color,texel,fast)) return fast;
#endif
    const auto env = unpack32(c.r(0xCA));]=])
  string(FIND "${_v20}" "${_old}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "V20 shader patch drift")
  endif()
  string(REPLACE "${_old}" "${_new}" _v20 "${_v20}")
  file(WRITE "${_src}" "${_v20}")
endif()
