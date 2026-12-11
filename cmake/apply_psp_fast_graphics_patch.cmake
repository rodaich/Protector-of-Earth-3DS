# Performance profile for the generic software GE renderer. It keeps PSP
# coordinates, depth, coverage, alpha/stencil and compositing semantics.
# Only opaque transformed textured triangles may reuse one shading result
# per 2x2 fragment block. UI/alpha/blended/clear draws retain full detail.
set(_fast_src "${BEN10_P3P3DS_ROOT}/core/src/ge/software_renderer.cpp")
file(READ "${_fast_src}" _fast)
if(NOT _fast MATCHES "PSP_FAST_GRAPHICS_TILE")
  function(_psp_fast_replace OLD NEW)
    string(FIND "${_fast}" "${OLD}" _found)
    if(_found EQUAL -1)
      message(FATAL_ERROR "Pinned rasterizer no longer matches performance patch: ${OLD}")
    endif()
    string(REPLACE "${OLD}" "${NEW}" _updated "${_fast}")
    set(_fast "${_updated}" PARENT_SCOPE)
  endfunction()
  # Fast opaque fragment store: preserve the old stencil bits without
  # expanding the old RGB color or running general blend arithmetic.
  _psp_fast_replace([=[    const auto old = read_color(cp, t.format);
    if (clear_mode) {]=] [=[    if (clear_mode) {
        const auto old = read_color(cp, t.format);]=])
  _psp_fast_replace([=[    auto out = c.enabled(0x21) ? blend(c, color, old) : color;]=] [=[
#ifdef PSP_FAST_GRAPHICS
    if (!c.enabled(0x21) && c.r(0xE8) == 0u) {
        if (t.format == 3u) {
            color[3] = cp[3]; store_color(cp, color, 3u);
        } else {
            std::uint16_t value = static_cast<std::uint16_t>(pack(color,t.format));
            const std::uint16_t alpha_mask = t.format == 1u ? 0x8000u : t.format == 2u ? 0xF000u : 0u;
            if (alpha_mask) {
                std::uint16_t previous; std::memcpy(&previous,cp,2);
                value = static_cast<std::uint16_t>((value & ~alpha_mask) | (previous & alpha_mask));
            }
            std::memcpy(cp,&value,2);
        }
        if (c.enabled(0x23) && !(c.r(0xE7) & 1u) && dp) std::memcpy(dp,&zi,2);
        ++stats.pixels;
        return;
    }
#endif
    const auto old = read_color(cp,t.format);
    auto out = c.enabled(0x21) ? blend(c, color, old) : color;]=])
  # Preserve exact pixel centers/depth and restrict coarse shading to
  # opaque 3D primitives. Small triangles naturally get full detail.
  _psp_fast_replace([=[        for (std::int32_t y = miny; y <= maxy; ++y)
            for (std::int32_t x = minx; x <= maxx; ++x) {
                const float px = x + 0.5f, py = y + 0.5f;
                float w0 = ((b.x - px) * (d.y - py) - (b.y - py) * (d.x - px)) / area;
                float w1 = ((d.x - px) * (a.y - py) - (d.y - py) * (a.x - px)) / area;]=] [=[
        // PSP_FAST_GRAPHICS_TILE: one RGB shading result per 2x2 block for
        // large opaque world geometry; still test every fragment separately.
        int block = 1;
#ifdef PSP_FAST_GRAPHICS
        if (!layout.through && tex && c.enabled(0x23) && !c.enabled(0x21)
            && !c.enabled(0x22) && !(c.r(0xD3)&1u) && c.r(0xE8)==0u
            && maxx-minx>=4 && maxy-miny>=4) block=2;
#endif
        const float inv_area=1.0f/area;
        const bool perspective=tex && !layout.through;
        const float ai=perspective?1.0f/a.w:0.0f, bi=perspective?1.0f/b.w:0.0f, di=perspective?1.0f/d.w:0.0f;
        const float au=a.u*ai, bu=b.u*bi, du=d.u*di, av=a.v*ai, bv=b.v*bi, dv=d.v*di;
        for (std::int32_t ty = miny; ty <= maxy; ty+=block)
            for (std::int32_t tx = minx; tx <= maxx; tx+=block) {
              std::array<std::uint8_t,4> tile_color{};
              bool tile_valid=false;
              for(std::int32_t y=ty;y<=maxy && y<ty+block;++y)
                for(std::int32_t x=tx;x<=maxx && x<tx+block;++x) {
                const float px = x + 0.5f, py = y + 0.5f;
                float w0 = ((b.x - px) * (d.y - py) - (b.y - py) * (d.x - px)) * inv_area;
                float w1 = ((d.x - px) * (a.y - py) - (d.y - py) * (a.x - px)) * inv_area;]=])
  _psp_fast_replace([=[                if (!depth_pass(x,y,z)) continue;
                std::array<std::uint8_t, 4> color = d.color;]=] [=[                if (!depth_pass(x,y,z)) continue;
                if(tile_valid && block==2) { write_pixel(c,target,x,y,tile_color,z,stats_); continue; }
                std::array<std::uint8_t, 4> color = d.color;]=])
  _psp_fast_replace([=[                    const float iw = w0 / a.w + w1 / b.w + w2 / d.w;
                    u = (w0 * a.u / a.w + w1 * b.u / b.w + w2 * d.u / d.w) / iw;
                    v = (w0 * a.v / a.w + w1 * b.v / b.w + w2 * d.v / d.w) / iw;]=] [=[                    const float iw = w0*ai+w1*bi+w2*di;
                    const float inv_w=1.0f/iw;
                    u=(w0*au+w1*bu+w2*du)*inv_w;
                    v=(w0*av+w1*bv+w2*dv)*inv_w;]=])
  _psp_fast_replace([=[                write_pixel(c, target, x, y, shade(c, tex, color, u, v), z, stats_);
            }
    };]=] [=[                tile_color=shade(c,tex,color,u,v);
                tile_valid=true;
                write_pixel(c,target,x,y,tile_color,z,stats_);
              }
            }
    };]=])
  file(WRITE "${_fast_src}" "${_fast}")
endif()
