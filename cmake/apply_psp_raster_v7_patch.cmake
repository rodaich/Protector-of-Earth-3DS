# Apply after V4 coarse shading; all new behavior is opt-in at compile time.
set(_v7_src "${BEN10_P3P3DS_ROOT}/core/src/ge/software_renderer.cpp")
set(_v7_header "${BEN10_P3P3DS_ROOT}/core/include/p3p3ds/ge/renderer.hpp")
configure_file("${BEN10_ROOT}/runtime/ben10/psp_raster_v7.hpp"
               "${BEN10_P3P3DS_ROOT}/core/src/ge/psp_raster_v7.hpp" COPYONLY)
file(READ "${_v7_header}" _v7_h)
if(NOT _v7_h MATCHES "raster_span_candidates")
  set(_old [=[    std::uint64_t prims{}, vertices{}, triangles{}, sprites{}, pixels{}, clears{}, transfers{};]=])
  set(_new [=[    std::uint64_t prims{}, vertices{}, triangles{}, sprites{}, pixels{}, clears{}, transfers{};
    std::uint64_t raster_span_candidates{}, raster_span_skipped{}, raster_span_triangles{}, raster_sprite_pixels{};]=])
  string(FIND "${_v7_h}" "${_old}" _pos)
  if(_pos EQUAL -1)
    message(FATAL_ERROR "V7 DrawStats patch drift")
  endif()
  string(REPLACE "${_old}" "${_new}" _v7_h "${_v7_h}")
  file(WRITE "${_v7_header}" "${_v7_h}")
endif()
file(READ "${_v7_src}" _v7)
if(NOT _v7 MATCHES "PSP_RASTER_V7_SPANS")
  function(_v7_replace OLD NEW)
    string(FIND "${_v7}" "${OLD}" _pos)
    if(_pos EQUAL -1)
      message(FATAL_ERROR "V7 raster patch drift: ${OLD}")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _out "${_v7}")
    set(_v7 "${_out}" PARENT_SCOPE)
  endfunction()
  _v7_replace([=[#include "psp_fast_texel.hpp"]=] [=[#include "psp_raster_v7.hpp"
#include "psp_fast_texel.hpp"]=])
  _v7_replace([=[        const float du = (x1 != x0) ? (b.u - a.u) / (b.x - a.x) : 0.0f, dv = (y1 != y0) ? (b.v - a.v) / (b.y - a.y) : 0.0f;]=] [=[
#ifdef PSP_RASTER_V7
        // No depth/alpha/blend/clear/stencil or texture side effects.
        if(!tex && target.color_base && !(c.r(0xD3)&1u) &&
           !c.enabled(0x21) && !c.enabled(0x22) && !c.enabled(0x23) &&
           !c.enabled(0x24) && c.r(0xE8)==0u) {
            const auto left=std::max<std::int32_t>({0,ix0,target.x1});
            const auto right=std::min(ix1,target.x2+1);
            const auto top=std::max<std::int32_t>({0,iy0,target.y1});
            const auto bottom=std::min(iy1,target.y2+1);
            if(left<right && top<bottom) {
                const auto n=static_cast<std::uint32_t>(right-left);
                const auto bpp=target.format==3u?4u:2u;
                const auto value=pack(b.color,target.format);
                for(auto y=top;y<bottom;++y) {
                    auto *row=target.color_base+(static_cast<std::uint32_t>(y)*target.color_stride+
                         static_cast<std::uint32_t>(left))*bpp;
                    ben10::raster_v7::fill_opaque(row,n,target.format,value);
                }
                const auto pixels=static_cast<std::uint64_t>(n)*static_cast<std::uint32_t>(bottom-top);
                stats_.pixels+=pixels;
                stats_.raster_sprite_pixels+=pixels;
            }
            return;
        }
#endif
        const float du = (x1 != x0) ? (b.u - a.u) / (b.x - a.x) : 0.0f, dv = (y1 != y0) ? (b.v - a.v) / (b.y - a.y) : 0.0f;]=])
  _v7_replace([=[        for (std::int32_t y = miny; y <= maxy; ++y) {
            if(coarse && ((y-miny)&1)==0) {]=] [=[
#ifdef PSP_RASTER_V7
        // PSP_RASTER_V7_SPANS: conservative bounds, original fragment test.
        const ben10::raster_v7::RowClip row_clip({a.x,a.y},{b.x,b.y},{d.x,d.y},area,minx,maxx,miny,maxy);
        if(row_clip.active()) {
            ++stats_.raster_span_triangles;
            stats_.raster_span_candidates+=static_cast<std::uint64_t>(maxx-minx+1)*(maxy-miny+1);
        }
#endif
        for (std::int32_t y = miny; y <= maxy; ++y) {
            if(coarse && ((y-miny)&1)==0) {]=])
  _v7_replace([=[            for (std::int32_t x = minx; x <= maxx; ++x) {
                const float px = x + 0.5f, py = y + 0.5f;]=] [=[
#ifdef PSP_RASTER_V7
            const auto span=row_clip.row(y,minx,maxx);
            if(row_clip.active()) {
                const auto remaining=std::max(0,span.last-span.first+1);
                stats_.raster_span_skipped+=static_cast<std::uint64_t>(maxx-minx+1-remaining);
            }
            for (std::int32_t x = span.first; x <= span.last; ++x) {
#else
            for (std::int32_t x = minx; x <= maxx; ++x) {
#endif
                const float px = x + 0.5f, py = y + 0.5f;]=])
  file(WRITE "${_v7_src}" "${_v7}")
endif()
