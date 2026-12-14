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
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
