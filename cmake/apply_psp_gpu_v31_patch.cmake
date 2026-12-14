# Apply only to a generated copy; preserve the pinned backend and its reference mode.
set(_v31_dir "${CMAKE_CURRENT_BINARY_DIR}/gpu-v31")
file(MAKE_DIRECTORY "${_v31_dir}")
file(READ "${BEN10_P3P3DS_ROOT}/platform/3ds/gpu_renderer.cpp" _cpp)
file(READ "${BEN10_P3P3DS_ROOT}/platform/3ds/gpu_renderer.hpp" _hpp)
function(v31_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V31 GPU patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
v31_replace(_hpp [=[std::uint64_t target_textures{}, cpu_presents{}, gpu_presents{}, cpu_to_target{}, frame_flushes{};]=] [=[std::uint64_t target_textures{}, cpu_presents{}, gpu_presents{}, cpu_to_target{}, frame_flushes{};
    std::uint64_t texture_recoveries{}, texture_failures{};
    std::uint64_t color_test_draws{}, alpha_mask_draws{};]=])
v31_replace(_hpp [=[    void evict_textures(std::uint32_t needed);]=] [=[    void evict_textures(std::uint32_t needed);
    void recover_texture_memory();]=])
v31_replace(_hpp [=[    std::unordered_map<std::uint64_t, CachedTexture> textures_;]=] [=[    // Equality compares the complete texture descriptor; hash collisions are harmless.
    using TextureKey = std::array<std::uint64_t, 9>;
    struct TextureKeyHash {
        std::size_t operator()(const TextureKey &key) const noexcept {
            std::uint64_t h=0xcbf29ce484222325ull;
            for (const auto v : key) { h ^= v; h *= 0x100000001b3ull; }
            return static_cast<std::size_t>(h ^ (h >> 32));
        }
    };
    std::unordered_map<TextureKey, CachedTexture, TextureKeyHash> textures_;]=])
v31_replace(_cpp [=[    bound_screen_ = false;
    for (auto &t : deferred_free_)]=] [=[    bound_screen_ = false;
    state_valid_ = false;
    fast_valid_ = false;
    bound_tex_ = nullptr;
    for (auto &t : deferred_free_)]=])
v31_replace(_cpp [=[const C3D_Tex *GpuRenderer::bind_texture(]=] [=[// Allocation can fail even with enough free bytes (fragmentation or live draws).
// Fence submissions before reclaiming any texture referenced by the GPU.
void GpuRenderer::recover_texture_memory() {
    flush_frame();
    for (auto &[key, entry] : textures_) C3D_TexDelete(&entry.tex);
    textures_.clear();
    texture_bytes_ = 0;
    state_valid_ = false;
    fast_valid_ = false;
    bound_tex_ = nullptr;
    ++gpu_stats_.texture_recoveries;
}

const C3D_Tex *GpuRenderer::bind_texture(]=])
v31_replace(_cpp [=[    std::uint64_t key = (static_cast<std::uint64_t>(info.address) << 32) ^
                        (static_cast<std::uint64_t>(info.format) << 4 | info.clut_format | (info.swizzled ? 0x100u : 0u)) ^
                        (static_cast<std::uint64_t>(info.width) << 12) ^ (static_cast<std::uint64_t>(info.height) << 20) ^
                        (static_cast<std::uint64_t>(info.stride) << 40);
    if (info.format >= 4) {
        key ^= static_cast<std::uint64_t>(r24(regs, 0xC5)) * 0x9E3779B97F4A7C15ull;
        key = (key ^ regs.clut_hash) * 0x100000001B3ull; // palette hash computed at LOADCLUT
    }]=] [=[    if (!info.width || !info.height || info.width > 512u || info.height > 512u) {
        ++gpu_stats_.texture_failures;
        return nullptr;
    }
    const TextureKey key = {
        info.address, info.format, info.clut_format, info.swizzled ? 1u : 0u,
        info.width, info.height, info.stride,
        info.format >= 4 ? r24(regs, 0xC5) : 0u,
        info.format >= 4 ? regs.clut_hash : 0u
    };]=])
v31_replace(_cpp [=[                    if (!C3D_TexInit(&entry.tex, static_cast<u16>(tw), static_cast<u16>(th), fmt)) return nullptr;]=] [=[                    if (!C3D_TexInit(&entry.tex, static_cast<u16>(tw), static_cast<u16>(th), fmt)) {
                        recover_texture_memory();
                        if (!C3D_TexInit(&entry.tex, static_cast<u16>(tw), static_cast<u16>(th), fmt)) {
                            ++gpu_stats_.texture_failures;
                            return nullptr;
                        }
                    }]=])
v31_replace(_cpp [=[    const bool sprites = prim == ge::Prim::Sprites;
    if (trace_]=] [=[    if (on(regs, 0x27)) ++gpu_stats_.color_test_draws;
    if (on(regs, 0x22) && ((r24(regs, 0xDB) >> 16) & 0xFFu) != 0xFFu) ++gpu_stats_.alpha_mask_draws;
    // Never replace an unavailable texture with a white untextured rectangle.
    // Keep previously drawn pixels; report the missing draw explicitly.
    if (textured && tex == nullptr) {
        ++gpu_stats_.skipped_prims;
        fast_valid_ = false;
        return;
    }
    const bool sprites = prim == ge::Prim::Sprites;
    if (trace_]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
