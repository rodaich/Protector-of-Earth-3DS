# V34: exact repeated-state admission and ARM11-friendly geometry preparation.
include("${BEN10_ROOT}/cmake/apply_psp_gpu_v33_patch.cmake")
function(v34_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V34 GPU patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
v34_replace(_hpp [=[            std::uint64_t h=0xcbf29ce484222325ull;
            for (const auto v : key) { h ^= v; h *= 0x100000001b3ull; }
            return static_cast<std::size_t>(h ^ (h >> 32));]=] [=[            std::uint32_t h=2166136261u;
            for (const auto v : key) {
                h=(h^static_cast<std::uint32_t>(v))*16777619u;
                h=(h^static_cast<std::uint32_t>(v>>32))*16777619u;
            }
            return h; // unordered_map still compares the entire key]=])
v34_replace(_hpp [=[    std::uint32_t arena_used_{};]=] [=[    std::uint32_t vertex_bytes_{1u<<20};
    std::uint32_t arena_used_{};]=])
v34_replace(_hpp [=[    std::uint64_t model_runs{};]=] [=[    std::uint64_t layout_cache_hits{}, layout_cache_misses{};
    std::uint64_t model_runs{};]=])
v34_replace(_hpp [=[    ge::VertexLayout fast_layout_{};]=] [=[    ge::VertexLayout fast_layout_{};
    ge::VertexLayout cached_layout_{};
    std::uint32_t cached_vtype_{~0u};]=])
v34_replace(_hpp [=[    [[nodiscard]] const GpuStats &gpu_stats() const { return gpu_stats_; }]=] [=[    [[nodiscard]] const GpuStats &gpu_stats() const { return gpu_stats_; }
    std::uint32_t vertex_arena_bytes() const { return vertex_bytes_; }]=])
v34_replace(_cpp [=[    arena_ = static_cast<std::uint8_t *>(linearAlloc(kVertexBytes + kIndexBytes));]=] [=[    // More room before a forced fence, without sacrificing the resident bank
    // on small heaps. Both choices remain within PICA's 16-bit index range.
    if (linearSpaceFree() >= (16u<<20)) vertex_bytes_ = 1536u<<10;
    static_assert((1536u<<10)/28u < 65536u);
    arena_ = static_cast<std::uint8_t *>(linearAlloc(vertex_bytes_ + kIndexBytes));
    if (!arena_ && vertex_bytes_ != kVertexBytes) {
        vertex_bytes_ = kVertexBytes;
        arena_ = static_cast<std::uint8_t *>(linearAlloc(vertex_bytes_ + kIndexBytes));
    }
    if (!arena_) throw std::bad_alloc{};]=])
v34_replace(_cpp [=[#include <cstring>]=] [=[#include <cstring>
#include <new>]=])
v34_replace(_cpp [=[arena_ + kVertexBytes, index_used_]=] [=[arena_ + vertex_bytes_, index_used_]=])
v34_replace(_cpp [=[if (bytes > kVertexBytes) return nullptr;]=] [=[if (bytes > vertex_bytes_) return nullptr;]=])
v34_replace(_cpp [=[if (at + bytes > kVertexBytes) {]=] [=[if (at + bytes > vertex_bytes_) {]=])
v34_replace(_cpp [=[arena_ + kVertexBytes + index_used_]=] [=[arena_ + vertex_bytes_ + index_used_]=])
v34_replace(_cpp [=[if (n * stride > kVertexBytes) {]=] [=[if (n * stride > vertex_bytes_) {]=])
v34_replace(_cpp [=[at < kVertexBytes ? (kVertexBytes - at) / stride]=] [=[at < vertex_bytes_ ? (vertex_bytes_ - at) / stride]=])
v34_replace(_cpp [=[    const auto layout = ge::vertex_layout(r24(regs, 0x12));]=] [=[    const auto vtype = r24(regs, 0x12);
    if (vtype != cached_vtype_) {
        cached_layout_ = ge::vertex_layout(vtype);
        cached_vtype_ = vtype;
        ++gpu_stats_.layout_cache_misses;
    } else ++gpu_stats_.layout_cache_hits;
    const auto layout = cached_layout_;]=])
v34_replace(_cpp [=[        sig_.clear();
        sig_.push_back(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(target)));
        sig_.push_back(static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(tex)));
        sig_.insert(sig_.end(), key.begin(), key.end());
        sig_.push_back(r24(regs, 0x12));
        for (std::uint32_t r : {0x42u, 0x43u, 0x44u, 0x45u, 0x46u, 0x47u, 0x48u, 0x49u, 0x4Au, 0x4Bu, 0x4Cu, 0x4Du, 0xC6u, 0xC7u})
            sig_.push_back(r24(regs, r));
        auto floats = [this](const float *f, std::size_t n) {
            const std::size_t at = sig_.size();
            sig_.resize(at + n);
            std::memcpy(&sig_[at], f, n * sizeof(float));
        };
        floats(regs.view.data(), 12);
        floats(regs.proj.data(), 16);
        floats(regs.world.data(), 12);
        if (layout.weights != 0u) floats(regs.bone.data(), 12u * std::min<std::uint32_t>(layout.weights, 8u));
        for (std::uint32_t i = 0; i < 5; ++i) sig_.push_back(regs.reg[0x17 + i]);
        for (std::uint32_t i = 0; i < 0x4B; ++i) sig_.push_back(regs.reg[0x50 + i]);
]=] [=[        const auto bones = 12u * std::min<std::uint32_t>(layout.weights, 8u);
        // Original signature: 2 pointers, 20 fragment words, VTYPE, 14
        // scalar registers, 40 matrix words, optional bones, 80 light words.
        sig_.resize(157u + bones);
        auto *out = sig_.data();
        *out++ = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(target));
        *out++ = static_cast<std::uint32_t>(reinterpret_cast<std::uintptr_t>(tex));
        std::memcpy(out,key.data(),key.size()*sizeof(*out)); out += key.size();
        *out++ = vtype;
        for (std::uint32_t r : {0x42u, 0x43u, 0x44u, 0x45u, 0x46u, 0x47u, 0x48u, 0x49u, 0x4Au, 0x4Bu, 0x4Cu, 0x4Du, 0xC6u, 0xC7u})
            *out++ = r24(regs,r);
        auto append = [&out](const void* data,std::size_t n) {
            std::memcpy(out,data,n*sizeof(*out)); out += n;
        };
        append(regs.view.data(),12); append(regs.proj.data(),16); append(regs.world.data(),12);
        if (bones) append(regs.bone.data(),bones);
        append(&regs.reg[0x17],5); append(&regs.reg[0x50],0x4B);
]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
