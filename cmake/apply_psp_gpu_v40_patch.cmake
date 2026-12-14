# V40 exact front cache and zero-copy matching of an existing batch signature.
include("${BEN10_ROOT}/cmake/apply_psp_gpu_v39_patch.cmake")
function(v40_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V40 GPU patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
v40_replace(_hpp [=[#include "psp_ge_v39.hpp"]=] [=[#include "psp_ge_v39.hpp"
#include "psp_ge_v40.hpp"]=])
v40_replace(_hpp [=[    std::uint64_t material_reuses()const{return material_reuses_;}]=] [=[    std::uint64_t material_reuses()const{return material_reuses_;}
    std::uint64_t v40_texture_front_hits()const{return v40_texture_front_hits_;}
    std::uint64_t v40_signature_joins()const{return v40_signature_joins_;}
    std::uint64_t v40_signature_builds()const{return v40_signature_builds_;}]=])
v40_replace(_hpp [=[    CachedTexture* last_texture_{};]=] [=[    CachedTexture* last_texture_{};
    psp::v40::TextureFront<CachedTexture> v40_texture_front_;
    std::uint64_t v40_texture_front_hits_{},v40_signature_joins_{},v40_signature_builds_{};]=])
v40_replace(_cpp [=[last_texture_=nullptr;]=] [=[last_texture_=nullptr;v40_texture_front_.clear();]=])
v40_replace(_cpp [=[    auto it = textures_.find(key);]=] [=[    if(auto* cached=v40_texture_front_.find(key);cached && cached->checked_frame==frame_) {
        ++texture_front_hits_;++v40_texture_front_hits_;++gpu_stats_.texture_hits;
        cached->last_frame=frame_;
        last_texture_key_=key;last_texture_=cached;
        scale_u=1.0f/static_cast<float>(cached->width);
        scale_v=1.0f/static_cast<float>(cached->height);
        return &cached->tex;
    }
    auto it = textures_.find(key);]=])
v40_replace(_cpp [=[    last_texture_=&it->second;]=] [=[    last_texture_=&it->second;
    v40_texture_front_.remember(key,last_texture_);]=])
v40_replace(_cpp [=[memory.raw_pointer(]=] [=[static_cast<const psprecomp::GuestMemory&>(memory).raw_pointer(]=])
v40_replace(_cpp [=[            info.format>=4 ? regs.clut_words : 0u,[&]{return ge::texture_hash(memory,regs,info);});]=] [=[            info.format>=4 ? regs.clut_words : 0u,[&]{return ge::texture_hash(memory,regs,info);},
            raw ? memory.v40_texture_epoch(info.address,span) : 0u);]=])
v40_replace(_cpp [=[        sig_.resize((lighting ? 157u : 78u) + bones);
        auto *out = sig_.data();
        *out++ = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(target));
        *out++ = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(tex));
        std::memcpy(out,key.data(),key.size()*sizeof(*out)); out += key.size();
        *out++ = vtype;
        for (std::uint32_t r : {0x42u, 0x43u, 0x44u, 0x45u, 0x46u, 0x47u, 0x48u, 0x49u, 0x4Au, 0x4Bu, 0x4Cu, 0x4Du, 0xC6u, 0xC7u})
            *out++ = (!tex && r>=0x48u && r<=0x4Bu) ? 0u : r24(regs,r);
        auto append = [&out](const void* data,std::size_t n) {
            std::memcpy(out,data,n*sizeof(*out)); out += n;
        };
        append(regs.view.data(),12); append(regs.proj.data(),16); append(regs.world.data(),12);
        if (bones) append(regs.bone.data(),bones);
        if (lighting) { append(&regs.reg[0x17],5); append(&regs.reg[0x50],0x4B); }
        else *out++=0u;
]=] [=[        const std::size_t sig_words=(lighting ? 157u : 78u)+bones;
        const auto emit_signature=[&](auto&& part) {
            const std::array<std::uint32_t,2> ptrs{
                static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(target)),
                static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(tex))};
            if(!part(ptrs.data(),ptrs.size()) || !part(key.data(),key.size()) || !part(&vtype,1))return false;
            const std::array<std::uint32_t,14> scalar{
                r24(regs,0x42),r24(regs,0x43),r24(regs,0x44),r24(regs,0x45),
                r24(regs,0x46),r24(regs,0x47),
                tex?r24(regs,0x48):0u,tex?r24(regs,0x49):0u,tex?r24(regs,0x4A):0u,tex?r24(regs,0x4B):0u,
                r24(regs,0x4C),r24(regs,0x4D),r24(regs,0xC6),r24(regs,0xC7)};
            if(!part(scalar.data(),scalar.size()) || !part(regs.view.data(),12) ||
               !part(regs.proj.data(),16) || !part(regs.world.data(),12))return false;
            if(bones && !part(regs.bone.data(),bones))return false;
            const std::uint32_t zero=0;
            return lighting ? (part(&regs.reg[0x17],5) && part(&regs.reg[0x50],0x4B)) : part(&zero,1);
        };
]=])
v40_replace(_cpp [=[        const bool join = batch_active_ && sig_ == batch_sig_;
        if (!join) {
            flush_batch();]=] [=[        const bool join = batch_active_ && psp::v40::signature_matches(batch_sig_,sig_words,emit_signature);
        if(join) ++v40_signature_joins_;
        if (!join) {
            flush_batch();
            psp::v40::signature_build(sig_,sig_words,emit_signature);
            ++v40_signature_builds_;]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
