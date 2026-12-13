# Exact repeated texture sampling for synchronous GE, never for render-to-texture
# feedback, unknown target mappings, asynchronous guest memory or replacement images.
set(_v22_src "${BEN10_P3P3DS_ROOT}/core/src/ge/software_renderer.cpp")
set(_v22_header "${BEN10_P3P3DS_ROOT}/core/include/p3p3ds/ge/renderer.hpp")
configure_file("${BEN10_ROOT}/runtime/ben10/psp_performance_v22.hpp"
               "${BEN10_P3P3DS_ROOT}/core/src/ge/psp_performance_v22.hpp" COPYONLY)
file(READ "${_v22_header}" _v22_h)
if(NOT _v22_h MATCHES "v22_texel_hits")
  set(_old [=[    std::uint64_t prims{}, vertices{}, triangles{}, sprites{}, pixels{}, clears{}, transfers{};]=])
  string(FIND "${_v22_h}" "${_old}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "V22 DrawStats patch drift")
  endif()
  string(REPLACE "${_old}" "${_old}\n    std::uint64_t v22_texel_hits{},v22_texel_misses{};" _v22_h "${_v22_h}")
  file(WRITE "${_v22_header}" "${_v22_h}")
endif()
file(READ "${_v22_src}" _v22)
if(NOT _v22 MATCHES "PSP_V22_TEXEL_MEMO")
  function(_v22_replace OLD NEW)
    string(FIND "${_v22}" "${OLD}" _pos)
    if(_pos EQUAL -1)
      message(FATAL_ERROR "V22 raster patch drift: ${OLD}")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _out "${_v22}")
    set(_v22 "${_out}" PARENT_SCOPE)
  endfunction()
  _v22_replace([=[#include "psp_fast_texel.hpp"]=] [=[#include "psp_fast_texel.hpp"
#include "psp_performance_v22.hpp"]=])
  _v22_replace([=[    ben10::FastTexelView live_texel{};]=] [=[    ben10::FastTexelView live_texel{};
#ifdef PSP_V22_TEXEL_MEMO
    mutable ben10::v22::TexelMemo memo{};
#endif]=])
  _v22_replace([=[    if(c.live_texel.base) return c.live_texel.sample(x,y);]=] [=[    if(c.live_texel.base) {
#ifdef PSP_V22_TEXEL_MEMO
        return c.memo.get(x,y,[&]{return c.live_texel.sample(x,y);});
#else
        return c.live_texel.sample(x,y);
#endif
    }]=])
  _v22_replace([=[    const bool flat = (c.r(0x50) & 1u) == 0u;]=] [=[
#ifdef PSP_V22_TEXEL_MEMO
    // Both destination spans must be contiguous and entirely separate from
    // the source. Pointer intervals also catch mirrored guest address aliases.
    if(c.live_texel.base && (c.live_texel.swizzled || c.live_texel.format>=4u) &&
       target.x2>=0 && target.y2>=0) {
        const auto color_span=(std::size_t(target.y2)*target.color_stride+target.x2+1u)*(target.format==3u?4u:2u);
        const auto depth_span=(std::size_t(target.y2)*target.depth_stride+target.x2+1u)*2u;
        c.memo.enabled=ben10::v22::disjoint(c.live_texel.base,c.live_texel.span_bytes,target.color_base,color_span) &&
            ben10::v22::disjoint(c.live_texel.base,c.live_texel.span_bytes,target.depth_base,depth_span);
    }
    struct MemoStats {
        const ben10::v22::TexelMemo &memo; DrawStats &stats;
        ~MemoStats(){stats.v22_texel_hits+=memo.hits;stats.v22_texel_misses+=memo.misses;}
    } memo_stats{c.memo,stats_};
#endif
    const bool flat = (c.r(0x50) & 1u) == 0u;]=])
  file(WRITE "${_v22_src}" "${_v22}")
endif()
