# V41: exact degenerate-index removal, not distance-based LOD.
include("${BEN10_ROOT}/cmake/apply_psp_gpu_v40_patch.cmake")
function(v41_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V41 GPU patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
v41_replace(_hpp [=[#include "psp_ge_v40.hpp"]=] [=[#include "psp_ge_v40.hpp"
#include "psp_hot_v41.hpp"]=])
v41_replace(_cpp [=[    auto tri = [this, &triangles](std::uint16_t a, std::uint16_t b, std::uint16_t c) {]=] [=[    auto tri = [this, &triangles, isize](std::uint16_t a, std::uint16_t b, std::uint16_t c) {
        // Only identical-index triangles, already expanded to triangle lists;
        // no change to strip winding, visible triangles, or guest geometry.
        if(isize && psp::v41::degenerate(a,b,c)) {
            ++psp::v41::profile.degenerate;
#ifdef PSP_V41_DROP_DEGENERATE
            return;
#endif
        }]=])
# V41.2 optional half-resolution GPU target. Do not alter logical PSP
# screen projection, render-to-texture UVs, CPU fallback or address ranges.
v41_replace(_hpp [=[#include "psp_hot_v41.hpp"]=] [=[#include "psp_hot_v41.hpp"
#include "psp_render_scale_v42.hpp"]=])
v41_replace(_hpp [=[    bool in_frame_{};]=] [=[    bool in_frame_{};
    bool half_resolution_{};
    bool simple_lighting_{};]=])
v41_replace(_hpp [=[    [[nodiscard]] const GpuStats &gpu_stats() const { return gpu_stats_; }]=] [=[    [[nodiscard]] const GpuStats &gpu_stats() const { return gpu_stats_; }
    [[nodiscard]] unsigned render_target_size() const noexcept {return psp::v42::physical_size(half_resolution_); }
    [[nodiscard]] bool simple_lighting() const noexcept {return simple_lighting_; }]=])
v41_replace(_cpp [=[    shared_depth_ = vramAlloc(C3D_CalcDepthBufSize(kTargetSize, kTargetSize, GPU_RB_DEPTH24_STENCIL8));]=] [=[    if (FILE *f=std::fopen("sdmc:/3ds/psp-iso/v42-half-resolution.flag","rb")) {
        std::fclose(f);half_resolution_=true;
    }
#ifdef PSP_V42_FAST
    half_resolution_=true;simple_lighting_=true;
#endif
#ifdef PSP_GE_V42
    if (FILE *f=std::fopen("sdmc:/3ds/psp-iso/v42-unlit.flag","rb")) {
        std::fclose(f);simple_lighting_=true;
    }
#endif
    shared_depth_ = vramAlloc(C3D_CalcDepthBufSize(render_target_size(), render_target_size(), GPU_RB_DEPTH24_STENCIL8));
    // If the reduced depth surface could not be allocated, retain the
    // existing full-resolution path and its normal allocation behavior.
    if(half_resolution_ && !shared_depth_) {
        half_resolution_=false;
        shared_depth_=vramAlloc(C3D_CalcDepthBufSize(kTargetSize,kTargetSize,GPU_RB_DEPTH24_STENCIL8));
    }]=])
v41_replace(_cpp [=[C3D_TexInitVRAM(&t.tex, kTargetSize, kTargetSize, GPU_RGBA8)]=] [=[C3D_TexInitVRAM(&t.tex, render_target_size(), render_target_size(), GPU_RGBA8)]=])
v41_replace(_cpp [=[    if (kTargetYSign > 0.0f) C3D_SetScissor(GPU_SCISSOR_NORMAL, x1, y1, x2 + 1u, y2 + 1u);
    else C3D_SetScissor(GPU_SCISSOR_NORMAL, x1, kTargetSize - 1u - y2, x2 + 1u, kTargetSize - y1);]=] [=[    if (half_resolution_) {
        // Bounds remain exclusive on the upper edge. Round outwards to
        // avoid losing the last row or column of an odd PSP rectangle.
        const auto lo=[](std::uint32_t v){return psp::v42::lower(v,true);};
        const auto hi=[](std::uint32_t v){return psp::v42::upper(v,true);};
        if(kTargetYSign>0.0f) C3D_SetScissor(GPU_SCISSOR_NORMAL,lo(x1),lo(y1),hi(x2+1u),hi(y2+1u));
        else C3D_SetScissor(GPU_SCISSOR_NORMAL,lo(x1),lo(kTargetSize-1u-std::min(y2,kTargetSize-1u)),hi(x2+1u),hi(kTargetSize-std::min(y1,kTargetSize)));
    } else if (kTargetYSign > 0.0f) C3D_SetScissor(GPU_SCISSOR_NORMAL, x1, y1, x2 + 1u, y2 + 1u);
    else C3D_SetScissor(GPU_SCISSOR_NORMAL, x1, kTargetSize - 1u - y2, x2 + 1u, kTargetSize - y1);]=])
# Only suppress lighting for textured transformed model draws. Preserve
# UI, untextured models, depth, alpha, skinning, matrices, and geometry.
v41_replace(_cpp [=[const bool lighting = on(regs,0x17);]=] [=[const bool lighting = on(regs,0x17) && !(simple_lighting_ && tex!=nullptr);]=])
v41_replace(_cpp [=[if (layout.through || !on(regs,0x17)) {]=] [=[if (layout.through || !on(regs,0x17) || (simple_lighting_ && textured)) {]=])
# V43: optional bounded temporal reuse of previously stable RAM model textures.
# Dynamic palettes/texture descriptors still change keys; VRAM and UI stay exact.
v41_replace(_hpp [=[    bool simple_lighting_{};]=] [=[    bool simple_lighting_{};
    bool v43_temporal_{};
    std::uint64_t v43_texture_skips_{};
public:
    std::uint64_t v43_texture_skips() const noexcept { return v43_texture_skips_; }
    bool v43_temporal() const noexcept { return v43_temporal_; }
private:]=])
v41_replace(_hpp [=[        std::uint64_t last_frame{}, checked_frame{};]=] [=[        std::uint64_t last_frame{}, checked_frame{};
        unsigned stable_checks{};
        std::uint64_t temporal_frame{};]=])
v41_replace(_cpp [=[    half_resolution_=true;simple_lighting_=true;]=] [=[    half_resolution_=true;simple_lighting_=true;
#ifdef PSP_GE_V43
    v43_temporal_=true;
    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v43-exact-textures.flag","rb")) {std::fclose(f);v43_temporal_=false;}
#endif]=])
v41_replace(_cpp [=[    if (last_texture_ && last_texture_key_==key && last_texture_->checked_frame==frame_) {]=] [=[    const bool temporal_allowed=v43_temporal_ && !through && (canonical&0x0F000000u)==0x08000000u;
    const auto current_texture=[&](const CachedTexture* t) {return t->checked_frame==frame_ || (temporal_allowed && t->temporal_frame==frame_);};
    if (last_texture_ && last_texture_key_==key && current_texture(last_texture_)) {]=])
v41_replace(_cpp [=[cached && cached->checked_frame==frame_]=] [=[cached && current_texture(cached)]=])
v41_replace(_cpp [=[    if (it != textures_.end() && it->second.checked_frame == frame_) {
        ++gpu_stats_.texture_hits;
    } else {]=] [=[    if (it != textures_.end() && current_texture(&it->second)) {
        ++gpu_stats_.texture_hits;
    } else if (temporal_allowed &&
               it!=textures_.end() && it->second.stable_checks>=2 &&
               frame_>it->second.checked_frame && frame_-it->second.checked_frame<=1u) {
        // At most one displayed frame without rechecking bytes. Never update
        // checked_frame here; the next frame must perform exact validation.
        it->second.temporal_frame=frame_;++v43_texture_skips_; ++gpu_stats_.texture_hits;
    } else {]=])
v41_replace(_cpp [=[            it->second.checked_frame = frame_;
            ++gpu_stats_.texture_hits;]=] [=[            it->second.checked_frame = frame_;
            if(it->second.stable_checks<3u) ++it->second.stable_checks;
            ++gpu_stats_.texture_hits;]=])
# Lower the speculative maximum only in V43 fast. The exact count is always retained;
# shorter reservations reduce forced arena submissions for small disjoint draws.
v41_replace(_cpp [=[            const std::uint32_t capacity = std::max(count, std::min<std::uint32_t>(kRunVertices, room >= count ? room : kRunVertices));]=] [=[            const std::uint32_t run_limit=v43_temporal_?256u:kRunVertices;
            const std::uint32_t capacity = std::max(count, std::min<std::uint32_t>(run_limit, room >= count ? room : run_limit));]=])
v41_replace(_hpp [=[psp::v40::TextureFront<CachedTexture> v40_texture_front_;]=] [=[#ifdef PSP_GE_V43
    psp::v40::TextureFront<CachedTexture,128> v40_texture_front_;
#else
    psp::v40::TextureFront<CachedTexture> v40_texture_front_;
#endif]=])
# V44: packed vertex conversion avoids constructing a temporary model array.
v41_replace(_hpp [=[#include "psp_render_scale_v42.hpp"]=] [=[#include "psp_render_scale_v42.hpp"
#include "psp_packed_vertices_v44.hpp"]=])
v41_replace(_hpp [=[    bool v43_temporal_{};]=] [=[    bool v43_temporal_{};
    bool v44_fast_{},v44_effects_{};
    std::uint64_t v44_fused_vertices_{},v44_effect_draws_{};
public:
    std::uint64_t v44_fused_vertices() const noexcept {return v44_fused_vertices_;}
    std::uint64_t v44_effect_draws() const noexcept {return v44_effect_draws_;}
    bool v44_effects() const noexcept {return v44_effects_;}
private:]=])
v41_replace(_cpp [=[    v43_temporal_=true;]=] [=[    v43_temporal_=true;
#ifdef PSP_GE_V44
    v44_fast_=true;
#ifdef PSP_V44_EFFECTS
    v44_effects_=true;
    if(FILE* f=std::fopen("sdmc:/3ds/psp-iso/v44-effects-reference.flag","rb")) {std::fclose(f);v44_effects_=false;}
#endif
#endif]=])
# Restore the V42 reservation to remove the V43 change from the comparison.
v41_replace(_cpp [=[const std::uint32_t run_limit=v43_temporal_?256u:kRunVertices;]=] [=[const std::uint32_t run_limit=(v43_temporal_&&!v44_fast_)?256u:kRunVertices;]=])
# Stagger exact texture validation instead of many stable textures expiring
# in the same displayed frame. The original exact SD override still works.
v41_replace(_cpp [=[frame_-it->second.checked_frame<=1u) {]=] [=[frame_-it->second.checked_frame<=(v44_fast_?2u+(((canonical>>4)^(canonical>>8)^(canonical>>12))&1u):1u)) {]=])
# Avoid vertex conversion, texture lookup, state changes and submission for
# a narrowly defined class of effects. This is intentionally optional.
v41_replace(_cpp [=[    if (stride == 0u) return;
    timed_ =]=] [=[    if (stride == 0u) return;
    if (v44_effects_ && count<=12u && on(regs,0x21) && !on(regs,0x22) &&
        (!on(regs,0x23)||(r24(regs,0xE7)&1u)!=0u)) {
        const auto effect_layout=ge::vertex_layout(r24(regs,0x12));
        const bool effect_tri=prim==ge::Prim::Triangles||prim==ge::Prim::TriangleStrip||prim==ge::Prim::TriangleFan;
        if(psp::v44::omit_effect(true,effect_layout.through,(r24(regs,0xD3)&1u)!=0u,
           ge::draw_is_textured(regs,effect_layout),on(regs,0x21),
           on(regs,0x23)&&(r24(regs,0xE7)&1u)==0u,on(regs,0x22),effect_tri,count)) {
            ++v44_effect_draws_; return;
        }
    }
    timed_ =]=])
v41_replace(_cpp [=[    auto unpack = [&](std::uint8_t *dst) {
        if (model_.size() < n) model_.resize(n);]=] [=[    auto unpack = [&](std::uint8_t *dst) {
        if(v44_fast_ && !layout.through && layout.morphs<=1u && layout.size &&
           std::uint64_t(n)*layout.size<=0xffffffffu &&
           std::uint64_t(vertex_address)+std::uint64_t(lo)*layout.size<=0xffffffffu) {
            const auto* src=static_cast<const psprecomp::GuestMemory&>(memory).raw_pointer(vertex_address+lo*layout.size,n*layout.size);
            if(src) {
                const ge::ModelVertex blank{};
                const float defaults[8]={blank.pos[0],blank.pos[1],blank.pos[2],blank.normal[0],blank.normal[1],blank.normal[2],blank.uv[0],blank.uv[1]};
                const auto c=r24(regs,0x55);
                const std::uint8_t rgba[4]={static_cast<std::uint8_t>(c),static_cast<std::uint8_t>(c>>8),static_cast<std::uint8_t>(c>>16),static_cast<std::uint8_t>(r24(regs,0x58))};
                if(psp::v44::pack(layout,src,n,dst,stride,defaults,rgba,blank.weights)) {
                    v44_fused_vertices_+=n; return;
                }
            }
        }
        if (model_.size() < n) model_.resize(n);]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
