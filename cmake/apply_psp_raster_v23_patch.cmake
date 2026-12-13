# Both optimizations preserve the existing reference output. No guest memory
# writes are removed and no texture contents survive a draw boundary.
set(_src "${BEN10_P3P3DS_ROOT}/core/src/ge/software_renderer.cpp")
set(_hdr "${BEN10_P3P3DS_ROOT}/core/include/p3p3ds/ge/renderer.hpp")
configure_file("${BEN10_ROOT}/runtime/ben10/psp_raster_v23.hpp"
 "${BEN10_P3P3DS_ROOT}/core/src/ge/psp_raster_v23.hpp" COPYONLY)
file(READ "${_hdr}" _h)
if(NOT _h MATCHES "v23_sprite_rows_reused")
  string(REPLACE "v22_texel_hits{},v22_texel_misses{};" "v22_texel_hits{},v22_texel_misses{};\n    std::uint64_t v23_sprite_rows_reused{},v23_sprite_shades_avoided{};" _h "${_h}")
  file(WRITE "${_hdr}" "${_h}")
endif()
file(READ "${_src}" _v23)
if(NOT _v23 MATCHES "PSP_V23_DEPTH_PRETEST")
  function(_v23_replace OLD NEW)
    string(FIND "${_v23}" "${OLD}" _pos)
    if(_pos EQUAL -1)
      message(FATAL_ERROR "V23 patch drift: ${OLD}")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _out "${_v23}")
    set(_v23 "${_out}" PARENT_SCOPE)
  endfunction()
  _v23_replace([=[#include "psp_performance_v22.hpp"]=] [=[#include "psp_performance_v22.hpp"
#include "psp_raster_v23.hpp"]=])
  _v23_replace([=[    const auto mode = c.r(0xDF);
    const auto fa = unpack32(c.r(0xE0)), fb = unpack32(c.r(0xE1));]=] [=[
    const auto mode = c.r(0xDF);
#ifdef PSP_V23_SPRITE_ROW
    if((mode&0xfffu)==0x032u) {
        if(s[3]==255u)return s;
        if(s[3]==0u){d[3]=s[3];return d;}
        for(unsigned ch=0;ch<3;++ch)s[ch]=ben10::v23::alpha_blend_channel(s[ch],d[ch],s[3]);
        return s;
    }
#endif
    const auto fa = unpack32(c.r(0xE0)), fb = unpack32(c.r(0xE1));]=])
  _v23_replace([=[                 float z, DrawStats &stats) {]=] [=[                 float z, DrawStats &stats, bool depth_pretested=false) {]=])
  _v23_replace([=[    if (c.enabled(0x23) && dp != nullptr) { // depth test]=] [=[
    // PSP_V23_DEPTH_PRETEST: depth_pass used the same address and exact z;
    // between the two checks interpolation and sampling only read memory.
#ifdef PSP_V23_SPRITE_ROW
    const bool needs_depth_test=!depth_pretested;
#else
    (void)depth_pretested;
    const bool needs_depth_test=true;
#endif
    if (c.enabled(0x23) && dp != nullptr && needs_depth_test) { // depth test]=])
  _v23_replace([=[write_pixel(c, target, x, y, shade(c, tex, b.color, u, v), b.z, stats_);]=] [=[write_pixel(c, target, x, y, shade(c, tex, b.color, u, v), b.z, stats_,true);]=])
  _v23_replace([=[write_pixel(c,target,x,y,coarse_colors[tile],z,stats_);]=] [=[write_pixel(c,target,x,y,coarse_colors[tile],z,stats_,true);]=])
  _v23_replace([=[write_pixel(c,target,x,y,shaded,z,stats_);]=] [=[write_pixel(c,target,x,y,shaded,z,stats_,true);]=])
  _v23_replace([=[        for (std::int32_t y = std::max(iy0, target.y1); y < iy1 && y <= target.y2; ++y)]=] [=[
#ifdef PSP_V23_SPRITE_ROW
        // Magnified, nearest-filtered sprites: shade the source row once.
        // Retain every blend, alpha test, stencil bit and destination write.
        // Only synchronous, disjoint live textures; unknown spans fail closed.
        const auto left=std::max<std::int32_t>({0,ix0,target.x1});
        const auto right=std::min(ix1,target.x2+1);
        const auto top=std::max<std::int32_t>({0,iy0,target.y1});
        const auto bottom=std::min(iy1,target.y2+1);
        if(tex && c.live_texel.base && !c.replacement && !c.enabled(0x23) &&
           !(c.r(0xD3)&1u) && right-left>=32 && right-left<=1024 && bottom-top>=8 &&
           std::isfinite(dv) && std::abs(dv)<0.75f) {
            const auto cs=(std::size_t(target.y2)*target.color_stride+target.x2+1u)*(target.format==3u?4u:2u);
            const auto ds=(std::size_t(target.y2)*target.depth_stride+target.x2+1u)*2u;
            int low_row,high_row;
            const auto row_v=[&](int y){return a.v+(y+0.5f-a.y)*dv;};
            if(ben10::v22::disjoint(c.live_texel.base,c.live_texel.span_bytes,target.color_base,cs) &&
               ben10::v22::disjoint(c.live_texel.base,c.live_texel.span_bytes,target.depth_base,ds) &&
               ben10::v23::texel_row(row_v(top),texture.height,(c.r(0xC7)>>8)&1u,low_row) &&
               ben10::v23::texel_row(row_v(bottom-1),texture.height,(c.r(0xC7)>>8)&1u,high_row)) {
                ben10::v23::SpriteRow row;
                const auto n=static_cast<unsigned>(right-left);
                for(auto y=top;y<bottom;++y) {
                    const auto v=row_v(y);
                    int ty;
                    if(!ben10::v23::texel_row(v,texture.height,(c.r(0xC7)>>8)&1u,ty)) {
                        // Defensive fallback retains the reference path for this row.
                        for(auto x=left;x<right;++x)
                            write_pixel(c,target,x,y,shade(c,tex,b.color,a.u+(x+0.5f-a.x)*du,v),b.z,stats_,true);
                        row.last=-1;continue;
                    }
                    if(row.prepare(ty,n,[&](unsigned i){
                        const auto x=left+static_cast<int>(i);
                        return shade(c,tex,b.color,a.u+(x+0.5f-a.x)*du,v);
                    })) {
                        ++stats_.v23_sprite_rows_reused;stats_.v23_sprite_shades_avoided+=n;
                    }
                    for(unsigned i=0;i<n;++i) write_pixel(c,target,left+static_cast<int>(i),y,row.colors[i],b.z,stats_,true);
                }
                return;
            }
        }
#endif
        for (std::int32_t y = std::max(iy0, target.y1); y < iy1 && y <= target.y2; ++y)]=])
  file(WRITE "${_src}" "${_v23}")
endif()
