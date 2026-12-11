# Keep the reference path for unverified spans and unsupported formats.
set(_live_sw "${BEN10_P3P3DS_ROOT}/core/src/ge/software_renderer.cpp")
configure_file("${BEN10_ROOT}/runtime/ben10/psp_fast_texel.hpp"
    "${BEN10_P3P3DS_ROOT}/core/src/ge/psp_fast_texel.hpp" COPYONLY)
file(READ "${_live_sw}" _live)
if(NOT _live MATCHES "PSP_LIVE_TEXEL_VIEW")
  function(_live_replace OLD NEW)
    string(FIND "${_live}" "${OLD}" _found)
    if(_found EQUAL -1)
      message(FATAL_ERROR "Pinned renderer does not match live-texel patch: ${OLD}")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _updated "${_live}")
    set(_live "${_updated}" PARENT_SCOPE)
  endfunction()
  _live_replace([=[#include <cstring>]=] [=[#include <cstring>
#include "psp_fast_texel.hpp" // PSP_LIVE_TEXEL_VIEW]=])
  _live_replace([=[    const ReplacementImage *replacement{};]=] [=[    const ReplacementImage *replacement{};
    ben10::FastTexelView live_texel{};]=])
  _live_replace([=[    return fetch_texel(c.memory, c.g, t, coord(u, t.width, wrap & 1u), coord(v, t.height, (wrap >> 8) & 1u));]=] [=[    const auto x=coord(u,t.width,wrap&1u), y=coord(v,t.height,(wrap>>8)&1u);
    if(c.live_texel.base) return c.live_texel.sample(x,y);
    return fetch_texel(c.memory,c.g,t,x,y);]=])
  _live_replace([=[    const Texture texture = textured ? texture_info(regs) : Texture{};]=] [=[    const Texture texture = textured ? texture_info(regs) : Texture{};
    if(textured)c.live_texel.init(memory,texture,regs);]=])
  file(WRITE "${_live_sw}" "${_live}")
endif()
