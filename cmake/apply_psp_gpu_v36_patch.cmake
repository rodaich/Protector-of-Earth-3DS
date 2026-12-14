# V36: exact texture identity memoization, last descriptor reuse, tiled scanout.
include("${BEN10_ROOT}/cmake/apply_psp_gpu_v35_patch.cmake")
function(v36_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V36 GPU patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
v36_replace(_hpp [=[#include "psp_gpu_geometry_v35.hpp"]=] [=[#include "psp_gpu_geometry_v35.hpp"
#include "psp_texture_identity_v36.hpp"]=])
v36_replace(_hpp [=[    std::unordered_map<TextureKey, CachedTexture, TextureKeyHash> textures_;]=] [=[    std::unordered_map<TextureKey, CachedTexture, TextureKeyHash> textures_;
    psp::v36::TextureIdentity texture_identity_;
    TextureKey last_texture_key_{};
    CachedTexture* last_texture_{};
    std::uint64_t texture_front_hits_{}, unlit_batches_{};]=])
v36_replace(_hpp [=[    std::uint32_t transient_vertex_arena_bytes() const { return transient_vertex_bytes_; }]=] [=[    std::uint32_t transient_vertex_arena_bytes() const { return transient_vertex_bytes_; }
    void set_texture_identity_budget(std::size_t bytes) { texture_identity_.set_budget(bytes); }
    const psp::v36::TextureStats& texture_identity_stats() const { return texture_identity_.stats(); }
    std::uint64_t texture_front_hits() const { return texture_front_hits_; }
    std::uint64_t unlit_batches() const { return unlit_batches_; }]=])
v36_replace(_cpp [=[#include "ge_shbin.h"]=] [=[#include "ge_shbin.h"
#include "psp_scanout_tile_v36.hpp"]=])
v36_replace(_cpp [=[    auto it = textures_.find(key);
    if (it != textures_.end() && it->second.checked_frame == frame_) {]=] [=[    // Pointer references survive unordered_map rehash; all erasures clear it.
    if (last_texture_ && last_texture_key_==key && last_texture_->checked_frame==frame_) {
        ++texture_front_hits_;
        ++gpu_stats_.texture_hits;
        last_texture_->last_frame=frame_;
        scale_u=1.0f/static_cast<float>(last_texture_->width);
        scale_v=1.0f/static_cast<float>(last_texture_->height);
        return &last_texture_->tex;
    }
    auto it = textures_.find(key);
    if (it != textures_.end() && it->second.checked_frame == frame_) {]=])
v36_replace(_cpp [=[        const std::uint64_t hash = ge::texture_hash(memory, regs, info);]=] [=[        const auto span=psp::v36::texture_span(info.width,info.height,info.stride,info.format,info.swizzled);
        const auto* raw=span ? memory.raw_pointer(info.address,span) : nullptr;
        const std::uint64_t hash=texture_identity_.get(key,raw,span,regs.clut.data(),
            info.format>=4 ? regs.clut_words : 0u,[&]{return ge::texture_hash(memory,regs,info);});]=])
v36_replace(_cpp [=[                textures_.erase(it);]=] [=[                last_texture_=nullptr;
                textures_.erase(it);]=])
v36_replace(_cpp [=[        textures_.erase(oldest);]=] [=[        last_texture_=nullptr;
        textures_.erase(oldest);]=])
v36_replace(_cpp [=[    return &it->second.tex;]=] [=[    last_texture_key_=key;
    last_texture_=&it->second;
    return &it->second.tex;]=])
v36_replace(_cpp [=[    std::array<std::uint32_t, 5 + 0x4B + 1> lkey{};]=] [=[    if (layout.through || !on(regs,0x17)) {
        // Shader cannot read any of the light uniforms in this mode. Keep the
        // last enabled setup intact so it can be restored without rebuilding.
        set_bool(u_.light,false);
        ++unlit_batches_;
        return;
    }
    std::array<std::uint32_t, 5 + 0x4B + 1> lkey{};]=])
v36_replace(_cpp [=[    for (std::uint32_t y = 0; y < 272u; ++y)
        for (std::uint32_t x = 0; x < 480u; ++x) {
            std::uint32_t rgba = 0xFF000000u;
            if (src != nullptr) {
                const std::uint8_t *p = src + (y * stride + x) * bpp;
                if (bpp == 4u) rgba = p[0] | (p[1] << 8) | (p[2] << 16) | 0xFF000000u;
                else {
                    const auto c = ge::unpack16(p[0] | (p[1] << 8), format);
                    rgba = c[0] | (c[1] << 8) | (c[2] << 16) | 0xFF000000u;
                }
            }
            dst[tiled_index(x, tiled_row(y, kTargetSize), kTargetSize)] = to_rgba8(rgba);
        }]=] [=[    static_assert(kTargetSize==512);
    psp::v36::tile_scanout(dst,stride>=480u ? src : nullptr,stride,bpp,[format](std::uint16_t p) {
        const auto c=ge::unpack16(p,format);
        return std::uint32_t(c[0])|(std::uint32_t(c[1])<<8)|(std::uint32_t(c[2])<<16);
    });]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
