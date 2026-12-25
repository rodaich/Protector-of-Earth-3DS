# Keep the V32 asset format. Fix the memory ownership and allocation policy in
# the generated GPU backend, without modifying the pinned dependency.
include("${BEN10_ROOT}/cmake/apply_psp_gpu_v32_patch.cmake")
function(v33_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V33 GPU patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
v33_replace(_hpp [=[    std::uint64_t texture_recoveries{}, texture_failures{};]=] [=[    std::uint64_t texture_recoveries{}, texture_failures{};
    std::uint64_t texture_evictions{}, texture_forced_evictions{}, texture_peak_bytes{};]=])
v33_replace(_hpp [=[    void recover_texture_memory();]=] [=[    bool init_texture(C3D_Tex* tex, u16 w, u16 h, GPU_TEXCOLOR fmt, std::uint32_t bytes);]=])
v33_replace(_hpp [=[    std::uint32_t texture_bytes_{};]=] [=[    std::uint32_t texture_bytes_{};
    std::uint32_t texture_budget_{};]=])
v33_replace(_hpp [=[    bool load_native_textures(const char* path) { return native_textures_.open(path); }]=] [=[    bool load_native_textures(const char* path) { return native_textures_.open(path); }
    void set_native_resident_budget(std::size_t bytes) { native_textures_.set_resident_budget(bytes); }
    std::size_t native_resident_capacity() const { return native_textures_.resident_capacity(); }
    std::uint32_t texture_budget() const { return texture_budget_; }]=])
v33_replace(_cpp [=[constexpr std::uint32_t kTextureBudget = 6u << 20;  // linear memory for decoded textures]=] [=[constexpr std::uint32_t kTextureBudget = 14u << 20; // upper bound, actual allocation is measured below]=])
v33_replace(_cpp [=[    targets_.reserve(kMaxTargets);
}]=] [=[    targets_.reserve(kMaxTargets);
    // Other GPU/DSP buffers are allocated already. Keep linear headroom for
    // later allocations and never assume the New 3DS budget on smaller models.
    const auto free = static_cast<std::uint32_t>(linearSpaceFree());
    constexpr std::uint32_t reserve = 1u << 20;
    // V475: only raise the cap if *actual* free linear memory permits.
    // Old/smaller allocation remains identical; preserve the existing 1 MiB reserve.
    const std::uint32_t measured_cap = free >= (16u << 20) ? (18u << 20) : kTextureBudget;
    texture_budget_ = std::min(measured_cap, free > reserve ? free-reserve : free);
}]=])
v33_replace(_cpp [=[    while (texture_bytes_ + needed > kTextureBudget) {]=] [=[    while (texture_bytes_ + needed > texture_budget_) {]=])
v33_replace(_cpp [=[        C3D_TexDelete(&oldest->second.tex);
        textures_.erase(oldest);]=] [=[        C3D_TexDelete(&oldest->second.tex);
        textures_.erase(oldest);
        ++gpu_stats_.texture_evictions;]=])
v33_replace(_cpp [=[// Allocation can fail even with enough free bytes (fragmentation or live draws).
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
}]=] [=[// Allocation recovery never discards the entire GPU cache by default.
// Once C3D_FrameBegin has fenced previous draws, even this frame's oldest
// texture can be safely reclaimed. Retry incrementally for fragmentation.
bool GpuRenderer::init_texture(C3D_Tex* tex, u16 w, u16 h, GPU_TEXCOLOR fmt, std::uint32_t bytes) {
    if (bytes > texture_budget_) return false;
    evict_textures(bytes);
    if (texture_bytes_ + bytes <= texture_budget_ && C3D_TexInit(tex,w,h,fmt)) return true;
    flush_frame();
    state_valid_ = false;
    fast_valid_ = false;
    bound_tex_ = nullptr;
    ++gpu_stats_.texture_recoveries;
    for (;;) {
        if (texture_bytes_ + bytes <= texture_budget_ && C3D_TexInit(tex,w,h,fmt)) return true;
        if (textures_.empty()) return false;
        auto oldest = std::min_element(textures_.begin(),textures_.end(),[](const auto& a,const auto& b) {
            return a.second.last_frame < b.second.last_frame;
        });
        texture_bytes_ -= oldest->second.bytes;
        C3D_TexDelete(&oldest->second.tex);
        textures_.erase(oldest);
        ++gpu_stats_.texture_evictions;
        ++gpu_stats_.texture_forced_evictions;
    }
}]=])
v33_replace(_cpp [=[                    evict_textures(rep->size);
                    const auto rfmt = static_cast<GPU_TEXCOLOR>(rep->format);
                    bool ok = C3D_TexInit(&entry.tex, rep->width, rep->height, rfmt);
                    if (!ok) {
                        evict_textures(kTextureBudget);
                        ok = C3D_TexInit(&entry.tex, rep->width, rep->height, rfmt);
                    }]=] [=[                    const auto rfmt = static_cast<GPU_TEXCOLOR>(rep->format);
                    bool ok = init_texture(&entry.tex, rep->width, rep->height, rfmt, rep->size);]=])
v33_replace(_cpp [=[                evict_textures(bytes);
                if (!C3D_TexInit(&entry.tex, static_cast<u16>(tw), static_cast<u16>(th), fmt)) {
                    evict_textures(kTextureBudget); // free everything not used by this frame and retry
                    if (!C3D_TexInit(&entry.tex, static_cast<u16>(tw), static_cast<u16>(th), fmt)) {
                        recover_texture_memory();
                        if (!C3D_TexInit(&entry.tex, static_cast<u16>(tw), static_cast<u16>(th), fmt)) {
                            ++gpu_stats_.texture_failures;
                            return nullptr;
                        }
                    }
                }]=] [=[                if (!init_texture(&entry.tex, static_cast<u16>(tw), static_cast<u16>(th),fmt,bytes)) {
                    ++gpu_stats_.texture_failures;
                    return nullptr;
                }]=])
v33_replace(_cpp [=[            texture_bytes_ += bytes;
            ++gpu_stats_.texture_uploads;]=] [=[            texture_bytes_ += bytes;
            gpu_stats_.texture_peak_bytes=std::max(gpu_stats_.texture_peak_bytes,static_cast<std::uint64_t>(texture_bytes_));
            ++gpu_stats_.texture_uploads;]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
