set(_src "${BEN10_P3P3DS_ROOT}/core/src/ge/software_renderer.cpp")
configure_file("${BEN10_ROOT}/runtime/ben10/psp_raster_v27.hpp"
 "${BEN10_P3P3DS_ROOT}/core/src/ge/psp_raster_v27.hpp" COPYONLY)
file(READ "${_src}" _v27)
if(NOT _v27 MATCHES "PSP_V27_FAST_FRAGMENTS")
  function(_v27_replace OLD NEW)
    string(FIND "${_v27}" "${OLD}" _pos)
    if(_pos EQUAL -1)
      message(FATAL_ERROR "V27 fragment patch drift: ${OLD}")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _out "${_v27}")
    set(_v27 "${_out}" PARENT_SCOPE)
  endfunction()
  _v27_replace([=[#include "psp_texture_v26.hpp"]=] [=[#include "psp_texture_v26.hpp"
#include "psp_raster_v27.hpp"]=])
  _v27_replace([=[    const auto zi = static_cast<std::uint16_t>(std::clamp(z, 0.0f, 65535.0f));
    const std::uint32_t bpp = t.format == 3 ? 4u : 2u;]=] [=[
#ifdef PSP_GE_V27
    // PSP_V27_FAST_FRAGMENTS: rejected alpha fragments cannot write either
    // destination. Depth address/quantization is unnecessary when disabled.
    const bool fast=ben10::v27::fast_fragments;
    if(fast && ben10::v27::alpha_required(clear,c.enabled(0x22))) {
        const auto at=c.r(0xDB),mask=(at>>16)&0xffu;
        if(!compare(at,color[3]&mask,((at>>8)&0xffu)&mask))return;
    }
    const bool need_depth=!fast || ben10::v27::depth_required(clear,c.enabled(0x23));
#else
    const bool need_depth=true;
#endif
    const auto zi = need_depth ? static_cast<std::uint16_t>(std::clamp(z, 0.0f, 65535.0f)) : std::uint16_t{0};
    const std::uint32_t bpp = t.format == 3 ? 4u : 2u;]=])
  _v27_replace([=[    auto *dp = t.depth_base ? t.depth_base + doff : pixel_ptr(c, t.depth_address + doff, 2u);]=] [=[    auto *dp = need_depth ? (t.depth_base ? t.depth_base + doff : pixel_ptr(c, t.depth_address + doff, 2u)) : nullptr;]=])
  _v27_replace([=[    if (c.enabled(0x22)) { // alpha test]=] [=[
#ifdef PSP_GE_V27
    if (!fast && c.enabled(0x22)) { // alpha test already evaluated above
#else
    if (c.enabled(0x22)) { // alpha test
#endif]=])
  file(WRITE "${_src}" "${_v27}")
endif()
