# Cache exact decoded texels across synchronous draw boundaries. Preserve the
# V22 per-draw fallback when source aliases render targets or is too large.
set(_src "${BEN10_P3P3DS_ROOT}/core/src/ge/software_renderer.cpp")
configure_file("${BEN10_ROOT}/runtime/ben10/psp_texture_v26.hpp"
 "${BEN10_P3P3DS_ROOT}/core/src/ge/psp_texture_v26.hpp" COPYONLY)
file(READ "${_src}" _v26)
if(NOT _v26 MATCHES "PSP_V26_TEXTURE_CACHE")
  function(_v26_replace OLD NEW)
    string(FIND "${_v26}" "${OLD}" _pos)
    if(_pos EQUAL -1)
      message(FATAL_ERROR "V26 raster patch drift: ${OLD}")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _out "${_v26}")
    set(_v26 "${_out}" PARENT_SCOPE)
  endfunction()
  _v26_replace([=[#include "psp_performance_v22.hpp"]=] [=[#include "psp_performance_v22.hpp"
#include "psp_texture_v26.hpp"]=])
  _v26_replace([=[    mutable ben10::v22::TexelMemo memo{};]=] [=[    mutable ben10::v22::TexelMemo memo{};
#ifdef PSP_V26_TEXTURE_CACHE
    ben10::v26::TextureCache::Entry *native_texture{};
#endif]=])
  _v26_replace([=[        return c.memo.get(x,y,[&]{return c.live_texel.sample(x,y);});]=] [=[
#ifdef PSP_V26_TEXTURE_CACHE
        if(c.native_texture) return ben10::v26::textures.sample(*c.native_texture,x,y,[&]{return c.live_texel.sample(x,y);});
#endif
        return c.memo.get(x,y,[&]{return c.live_texel.sample(x,y);});]=])
  _v26_replace([=[    struct MemoStats {]=] [=[
#ifdef PSP_V26_TEXTURE_CACHE
    if(c.memo.enabled && ben10::v26::textures.enabled) {
        const auto &t=c.live_texel;
        c.native_texture=ben10::v26::textures.prepare(t.base,t.span_bytes,
            {texture.width,texture.height,t.row_bytes,t.format,t.bits,t.swizzled},t.palette);
    }
#endif
    struct MemoStats {]=])
  file(WRITE "${_src}" "${_v26}")
endif()
