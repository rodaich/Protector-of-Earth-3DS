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
  # Clear rectangles dominate many GE lists. A contiguous row permits an
  # exact packed fill without redoing address validation, register reads,
  # pixel unpack/pack and depth conversion for every pixel. Wrapped rows,
  # textured clears and invalid spans fall through to the reference path.
  _psp_fast_replace([=[        const float du = (x1 != x0) ? (b.u - a.u) / (b.x - a.x) : 0.0f, dv = (y1 != y0) ? (b.v - a.v) / (b.y - a.y) : 0.0f;]=] [=[
#ifdef PSP_FAST_GRAPHICS
        const auto clear = c.r(0xD3);
        if ((clear & 1u) && !tex) {
            const auto left = std::max<std::int32_t>({0,ix0,target.x1});
            const auto right = std::min(ix1,target.x2+1);
            const auto top = std::max<std::int32_t>({0,iy0,target.y1});
            const auto bottom = std::min(iy1,target.y2+1);
            const auto bpp = target.format == 3u ? 4u : 2u;
            const auto rgb = target.format == 3u ? 0x00FFFFFFu : target.format == 2u ? 0x0FFFu :
                target.format == 1u ? 0x7FFFu : 0xFFFFu;
            const auto alpha = target.format == 3u ? 0xFF000000u : target.format == 2u ? 0xF000u :
                target.format == 1u ? 0x8000u : 0u;
            const auto mask = ((clear & 0x100u) ? rgb : 0u) | ((clear & 0x200u) ? alpha : 0u);
            const auto packed = pack(b.color,target.format);
            const auto depth = static_cast<std::uint16_t>(std::clamp(b.z,0.0f,65535.0f));
            for (auto y=top; y<bottom && left<right; ++y) {
                const auto n=static_cast<std::uint32_t>(right-left);
                auto *cp=pixel_ptr(c,target.color_address+(static_cast<std::uint32_t>(y)*target.color_stride+static_cast<std::uint32_t>(left))*bpp,n*bpp);
                auto *dp=(clear & 0x400u) ? pixel_ptr(c,target.depth_address+(static_cast<std::uint32_t>(y)*target.depth_stride+static_cast<std::uint32_t>(left))*2u,n*2u) : nullptr;
                if (!cp || ((clear & 0x400u) && !dp)) {
                    for(auto x=left;x<right;++x) write_pixel(c,target,x,y,b.color,b.z,stats_);
                    continue;
                }
                if (bpp==4u) {
                    for(std::uint32_t j=0;j<n;++j) {
                        if(mask) {
                            std::uint32_t v=packed;
                            if(mask!=0xFFFFFFFFu) { std::uint32_t old; std::memcpy(&old,cp+j*4u,4); v=(old&~mask)|(packed&mask); }
                            std::memcpy(cp+j*4u,&v,4);
                        }
                        if(dp) std::memcpy(dp+j*2u,&depth,2);
                    }
                } else {
                    for(std::uint32_t j=0;j<n;++j) {
                        if(mask) {
                            auto v=static_cast<std::uint16_t>(packed);
                            if(mask!=0xFFFFu) { std::uint16_t old; std::memcpy(&old,cp+j*2u,2); v=static_cast<std::uint16_t>((old&~mask)|(packed&mask)); }
                            std::memcpy(cp+j*2u,&v,2);
                        }
                        if(dp) std::memcpy(dp+j*2u,&depth,2);
                    }
                }
                stats_.pixels += n;
            }
            return;
        }
#endif
        const float du = (x1 != x0) ? (b.u - a.u) / (b.x - a.x) : 0.0f, dv = (y1 != y0) ? (b.v - a.v) / (b.y - a.y) : 0.0f;]=])
  # Preserve exact pixel centers/depth and restrict coarse shading to
  # opaque 3D primitives. Small triangles naturally get full detail.
  _psp_fast_replace([=[    auto triangle = [&](const Vertex &a, const Vertex &b, const Vertex &d) {]=] [=[
    // Scratch is reused for all triangles in one GE draw. Stamps avoid
    // clearing the color cache for each triangle.
    std::array<std::array<std::uint8_t,4>,512> coarse_colors;
    std::array<std::uint32_t,512> coarse_stamps{};
    std::uint32_t coarse_epoch=0;
    auto triangle = [&](const Vertex &a, const Vertex &b, const Vertex &d) {]=])
  _psp_fast_replace([=[        for (std::int32_t y = miny; y <= maxy; ++y)
            for (std::int32_t x = minx; x <= maxx; ++x) {
                const float px = x + 0.5f, py = y + 0.5f;
                float w0 = ((b.x - px) * (d.y - py) - (b.y - py) * (d.x - px)) / area;
                float w1 = ((d.x - px) * (a.y - py) - (d.y - py) * (a.x - px)) / area;]=] [=[
        // PSP_FAST_GRAPHICS_TILE: one RGB shading result per 2x2 block for
        // large opaque world geometry; still test every fragment separately.
        const bool coarse = !layout.through && tex && c.enabled(0x23) && !c.enabled(0x21)
            && !c.enabled(0x22) && !(c.r(0xD3)&1u) && c.r(0xE8)==0u
            && maxx-minx>=8 && maxy-miny>=8 && maxx-minx<1024;
        const float inv_area=1.0f/area;
        const bool perspective=tex && !layout.through;
        const float ai=perspective?1.0f/a.w:0.0f, bi=perspective?1.0f/b.w:0.0f, di=perspective?1.0f/d.w:0.0f;
        const float au=a.u*ai, bu=b.u*bi, du=d.u*di, av=a.v*ai, bv=b.v*bi, dv=d.v*di;
        for (std::int32_t y = miny; y <= maxy; ++y) {
            if(coarse && ((y-miny)&1)==0) {
                if(++coarse_epoch==0) { coarse_stamps.fill(0); ++coarse_epoch; }
            }
            for (std::int32_t x = minx; x <= maxx; ++x) {
                const float px = x + 0.5f, py = y + 0.5f;
                float w0 = ((b.x - px) * (d.y - py) - (b.y - py) * (d.x - px)) * inv_area;
                float w1 = ((d.x - px) * (a.y - py) - (d.y - py) * (a.x - px)) * inv_area;]=])
  _psp_fast_replace([=[                if (!depth_pass(x,y,z)) continue;
                std::array<std::uint8_t, 4> color = d.color;]=] [=[                if (!depth_pass(x,y,z)) continue;
                const auto tile=static_cast<unsigned>(x-minx)>>1u;
                if(coarse && coarse_stamps[tile]==coarse_epoch) {
                    write_pixel(c,target,x,y,coarse_colors[tile],z,stats_); continue;
                }
                std::array<std::uint8_t, 4> color = d.color;]=])
  _psp_fast_replace([=[                    const float iw = w0 / a.w + w1 / b.w + w2 / d.w;
                    u = (w0 * a.u / a.w + w1 * b.u / b.w + w2 * d.u / d.w) / iw;
                    v = (w0 * a.v / a.w + w1 * b.v / b.w + w2 * d.v / d.w) / iw;]=] [=[                    const float iw = w0*ai+w1*bi+w2*di;
                    const float inv_w=1.0f/iw;
                    u=(w0*au+w1*bu+w2*du)*inv_w;
                    v=(w0*av+w1*bv+w2*dv)*inv_w;]=])
  _psp_fast_replace([=[                write_pixel(c, target, x, y, shade(c, tex, color, u, v), z, stats_);
            }
    };]=] [=[                const auto shaded=shade(c,tex,color,u,v);
                if(coarse) { coarse_colors[tile]=shaded; coarse_stamps[tile]=coarse_epoch; }
                write_pixel(c,target,x,y,shaded,z,stats_);
            }
        }
    };]=])
  file(WRITE "${_fast_src}" "${_fast}")
endif()
