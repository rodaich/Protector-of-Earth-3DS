# Layer on the generated V31 backend; never alter the pinned dependency.
include("${BEN10_ROOT}/cmake/apply_psp_gpu_v31_patch.cmake")
function(v32_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V32 GPU patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
v32_replace(_hpp [=[#include "p3p3ds/ge/vertex_cache.hpp"]=] [=[#include "p3p3ds/ge/vertex_cache.hpp"
#include "psp_native_tex_v32.hpp"]=])
v32_replace(_hpp [=[    void set_texture_pack(std::shared_ptr<const ge::TexturePack> pack) {]=] [=[    bool load_native_textures(const char* path) { return native_textures_.open(path); }
    bool capture_native_textures(const char* path) { return native_textures_.capture(path); }
    void finish_native_capture() { native_textures_.finish_capture(); }
    const ben10::v32::Stats& native_texture_stats() const { return native_textures_.stats; }
    std::size_t native_texture_entries() const { return native_textures_.entries(); }
    std::uint64_t native_texture_read_ticks() const { return native_texture_read_ticks_; }
    void set_texture_pack(std::shared_ptr<const ge::TexturePack> pack) {]=])
v32_replace(_hpp [=[    std::unique_ptr<ge::TextureReplacer> replacer_;]=] [=[    std::unique_ptr<ge::TextureReplacer> replacer_;
    ben10::v32::Store native_textures_;
    std::uint64_t native_texture_read_ticks_{};]=])
v32_replace(_cpp [=[                ge::decode_texture(memory, regs, info, rgba_);
                for (std::uint32_t y = 0; y < th; ++y)
                    for (std::uint32_t x = 0; x < tw; ++x) {
                        const std::uint32_t c = rgba_[static_cast<std::size_t>(y % info.height) * info.width + (x % info.width)];
                        const std::uint32_t at = tiled_index(x, tiled_row(y, th), tw);
                        if (fmt == GPU_RGBA8) static_cast<std::uint32_t *>(entry.tex.data)[at] = to_rgba8(c);
                        else static_cast<std::uint16_t *>(entry.tex.data)[at] = to_16(c, fmt);
                    }]=] [=[                // The native cache uses the exact source hash and descriptor,
                // not the guest address. GPU-owned render targets returned above.
                auto native_key = key;
                native_key[0] = hash;
                const auto native_start = svcGetSystemTick();
                const bool prepared = native_textures_.read(native_key, entry.tex.data, bytes);
                native_texture_read_ticks_ += svcGetSystemTick() - native_start;
                if (!prepared) {
                    ge::decode_texture(memory, regs, info, rgba_);
                    native_textures_.record(native_key, rgba_.data(), rgba_.size());
                    // GE dimensions are powers of two; replace per-pixel division
                    // with exact masks (including repeating sub-8px dimensions).
                    for (std::uint32_t y = 0; y < th; ++y) {
                        const auto row = static_cast<std::size_t>(y & (info.height - 1u)) * info.width;
                        for (std::uint32_t x = 0; x < tw; ++x) {
                            const std::uint32_t c = rgba_[row + (x & (info.width - 1u))];
                            const std::uint32_t at = tiled_index(x, tiled_row(y, th), tw);
                            if (fmt == GPU_RGBA8) static_cast<std::uint32_t *>(entry.tex.data)[at] = to_rgba8(c);
                            else static_cast<std::uint16_t *>(entry.tex.data)[at] = to_16(c, fmt);
                        }
                    }
                }]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
