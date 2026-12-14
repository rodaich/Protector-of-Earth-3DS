# V39: immutable native bank, translated material templates, exact index ranges.
include("${BEN10_ROOT}/cmake/apply_psp_gpu_v38_patch.cmake")
function(v39_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V39 GPU patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
v39_replace(_hpp [=[#include "psp_gpu_geometry_v38.hpp"]=] [=[#include "psp_gpu_geometry_v38.hpp"
#include "psp_native_geometry_v39.hpp"
#include "psp_ge_v39.hpp"]=])
v39_replace(_hpp [=[    std::uint64_t unlit_batches() const { return unlit_batches_; }]=] [=[    std::uint64_t unlit_batches() const { return unlit_batches_; }
    bool load_native_geometry(const char* path,std::string_view digest,std::size_t budget) {return native_geometry_.load(path,digest,budget);}
    bool capture_native_geometry(const char* path,std::string_view digest) {return native_geometry_.capture(path,digest);}
    void finish_geometry_capture() {native_geometry_.finish();}
    const psp::v39::GeometryStats& native_geometry_stats()const{return native_geometry_.stats();}
    const psp::v39::IndexRanges& index_range_stats()const{return index_ranges_;}
    std::uint64_t material_translations()const{return material_translations_;}
    std::uint64_t material_reuses()const{return material_reuses_;}]=])
v39_replace(_hpp [=[    std::unique_ptr<psp::v38::LargeGeometry> large_geometry_;]=] [=[    std::unique_ptr<psp::v38::LargeGeometry> large_geometry_;
    psp::v39::NativeGeometry native_geometry_;
    psp::v39::IndexRanges index_ranges_;
    std::array<C3D_TexEnv,32> material_envs_{};
    C3D_TexEnv material_untextured_{};
    std::uint64_t material_translations_{},material_reuses_{};
    void init_material_templates();]=])
v39_replace(_cpp [=[    if (!textured) {
        C3D_TexEnvSrc(env, C3D_Both, GPU_PRIMARY_COLOR);
        C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
    } else {
        // Texture function (TFUNC 0xC9): modulate, decal, blend, replace, add;
        // bit 8 = use texture alpha, bit 16 = colour doubling.
        const auto func = r24(regs, 0xC9);
        const bool use_alpha = (func & 0x100u) != 0u;
        switch (func & 7u) {
        case 0:
            C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
            break;
        case 1:
            C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_TEXTURE0);
            C3D_TexEnvOpRgb(env, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_ALPHA);
            C3D_TexEnvFunc(env, C3D_RGB, GPU_INTERPOLATE);
            break;
        case 2:
            C3D_TexEnvSrc(env, C3D_RGB, GPU_CONSTANT, GPU_PRIMARY_COLOR, GPU_TEXTURE0);
            C3D_TexEnvFunc(env, C3D_RGB, GPU_INTERPOLATE);
            C3D_TexEnvColor(env, r24(regs, 0xCA) | 0xFF000000u);
            break;
        case 3:
            C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0);
            C3D_TexEnvFunc(env, C3D_RGB, GPU_REPLACE);
            break;
        default:
            C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env, C3D_RGB, GPU_ADD);
            break;
        }
        if ((func & 7u) == 1u || !use_alpha) {
            C3D_TexEnvSrc(env, C3D_Alpha, GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
        } else if ((func & 7u) == 3u) {
            C3D_TexEnvSrc(env, C3D_Alpha, GPU_TEXTURE0);
            C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
        } else {
            C3D_TexEnvSrc(env, C3D_Alpha, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env, C3D_Alpha, GPU_MODULATE);
        }
        if (func & 0x10000u) C3D_TexEnvScale(env, C3D_RGB, GPU_TEVSCALE_2);
    }

]=] [=[    if (!textured) *env=material_untextured_;
    else {
        const auto func=r24(regs,0xC9);
        *env=material_envs_[psp::v39::env_index(func)];
        if((func&7u)==2u) C3D_TexEnvColor(env,r24(regs,0xCA)|0xFF000000u);
    }

]=])
v39_replace(_cpp [=[void GpuRenderer::apply_fragment_state(]=] [=[void GpuRenderer::init_material_templates() {
    C3D_TexEnvInit(&material_untextured_);
    C3D_TexEnvSrc(&material_untextured_,C3D_Both,GPU_PRIMARY_COLOR);
    C3D_TexEnvFunc(&material_untextured_,C3D_Both,GPU_REPLACE);
    for(unsigned index=0;index<material_envs_.size();++index){
        auto* env=&material_envs_[index];
        C3D_TexEnvInit(env);
        // Texture function (TFUNC 0xC9): modulate, decal, blend, replace, add;
        // bit 8 = use texture alpha, bit 16 = colour doubling.
        const auto func = psp::v39::env_func(index);
        const bool use_alpha = (func & 0x100u) != 0u;
        switch (func & 7u) {
        case 0:
            C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env, C3D_RGB, GPU_MODULATE);
            break;
        case 1:
            C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_TEXTURE0);
            C3D_TexEnvOpRgb(env, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_ALPHA);
            C3D_TexEnvFunc(env, C3D_RGB, GPU_INTERPOLATE);
            break;
        case 2:
            C3D_TexEnvSrc(env, C3D_RGB, GPU_CONSTANT, GPU_PRIMARY_COLOR, GPU_TEXTURE0);
            C3D_TexEnvFunc(env, C3D_RGB, GPU_INTERPOLATE);
            C3D_TexEnvColor(env, 0xFF000000u); // per-draw constant set on the copied template
            break;
        case 3:
            C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0);
            C3D_TexEnvFunc(env, C3D_RGB, GPU_REPLACE);
            break;
        default:
            C3D_TexEnvSrc(env, C3D_RGB, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env, C3D_RGB, GPU_ADD);
            break;
        }
        if ((func & 7u) == 1u || !use_alpha) {
            C3D_TexEnvSrc(env, C3D_Alpha, GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
        } else if ((func & 7u) == 3u) {
            C3D_TexEnvSrc(env, C3D_Alpha, GPU_TEXTURE0);
            C3D_TexEnvFunc(env, C3D_Alpha, GPU_REPLACE);
        } else {
            C3D_TexEnvSrc(env, C3D_Alpha, GPU_TEXTURE0, GPU_PRIMARY_COLOR);
            C3D_TexEnvFunc(env, C3D_Alpha, GPU_MODULATE);
        }
        if (func & 0x10000u) C3D_TexEnvScale(env, C3D_RGB, GPU_TEVSCALE_2);
    }
}

void GpuRenderer::apply_fragment_state(]=])
v39_replace(_cpp [=[    C3D_Init(kCommandBufferBytes);]=] [=[    C3D_Init(kCommandBufferBytes);
    init_material_templates();]=])
v39_replace(_cpp [=[        sprites ? 1u : 0u, r24(regs, 0xD4), r24(regs, 0xD5)};]=] [=[        sprites ? 1u : 0u, r24(regs, 0xD4), r24(regs, 0xD5)};
    const auto material_state=psp::v39::material_key(key);]=])
v39_replace(_cpp [=[            if (!state_valid_ || key != frag_key_) {
                apply_fragment_state(regs, tex != nullptr, clear_mode, sprites);
                frag_key_ = key;
            }]=] [=[            if (!state_valid_ || material_state != frag_key_) {
                apply_fragment_state(regs, tex != nullptr, clear_mode, sprites);
                frag_key_ = material_state;++material_translations_;
            } else ++material_reuses_;]=])
v39_replace(_cpp [=[    if (!state_valid_ || key != frag_key_) {
        apply_fragment_state(regs, tex != nullptr, clear_mode, sprites);
        frag_key_ = key;
    }]=] [=[    if (!state_valid_ || material_state != frag_key_) {
        apply_fragment_state(regs, tex != nullptr, clear_mode, sprites);
        frag_key_ = material_state;++material_translations_;
    } else ++material_reuses_;]=])
v39_replace(_cpp [=[        lo = ~0u; hi = 0u;
        for (std::uint32_t i = 0; i < count; ++i) {
            const auto index = index_at(i);
            lo = std::min(lo, index);
            hi = std::max(hi, index);
        }]=] [=[        index_ranges_.range(index_address,count,isize,ip,index_at,lo,hi);]=])
v39_replace(_cpp [=[    const std::uint32_t raw_size = n * layout.size;
    const std::uint8_t *raw = use_host_cache]=] [=[    const std::uint32_t raw_size = n * layout.size;
    const auto material = layout.color_format >= 4u ? 0u : (r24(regs, 0x55) | ((r24(regs, 0x58) & 0xFFu) << 24));
    const psp::v39::GeometryKey native_key{{vertex_address+lo*layout.size,r24(regs,0x12),n,material,raw_size},stride};
    const auto* native_raw=(native_geometry_.active() && layout.morphs<=1u && native_key.valid())
        ? memory.raw_pointer(native_key.guest.address,raw_size):nullptr;
    if(native_raw && native_geometry_.lookup(native_key,native_raw,out))return;
    const std::uint8_t *raw = use_host_cache]=])
v39_replace(_cpp [=[    if (raw != nullptr) {
        const std::uint32_t material = layout.color_format >= 4u ? 0u : (r24(regs, 0x55) | ((r24(regs, 0x58) & 0xFFu) << 24));
        cached = vertex_cache_.get]=] [=[    if (raw != nullptr) {
        cached = vertex_cache_.get]=])
v39_replace(_cpp [=[    if (cached != nullptr) std::memcpy(out, cached, n * stride);
    else unpack(out);]=] [=[    if (cached != nullptr) std::memcpy(out, cached, n * stride);
    else unpack(out);
    if(native_raw && native_geometry_.capturing()) native_geometry_.remember(native_key,native_raw,out);]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
