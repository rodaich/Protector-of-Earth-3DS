# V35: cache exact prepared vertices in GPU-readable linear memory; write indices once.
include("${BEN10_ROOT}/cmake/apply_psp_gpu_v34_patch.cmake")
function(v35_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V35 GPU patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
v35_replace(_hpp [=[#include <memory>]=] [=[#include <memory>
#include "psp_gpu_geometry_v35.hpp"]=])
v35_replace(_hpp [=[    std::vector<std::uint16_t> batch_indices_;]=] [=[    std::uint32_t batch_index_count_{}; // written directly into the open GPU index arena]=])
v35_replace(_hpp [=[    std::uint32_t vertex_bytes_{1u<<20};]=] [=[    std::uint32_t vertex_bytes_{1u<<20};
    std::uint32_t transient_vertex_bytes_{1u<<20};
    std::unique_ptr<psp::v35::ResidentGeometry> resident_geometry_;]=])
v35_replace(_hpp [=[    std::uint32_t vertex_arena_bytes() const { return vertex_bytes_; }]=] [=[    std::uint32_t vertex_arena_bytes() const { return vertex_bytes_; }
    std::uint32_t transient_vertex_arena_bytes() const { return transient_vertex_bytes_; }
    psp::v35::Counters geometry_resident_stats() const {
        return resident_geometry_ ? resident_geometry_->stats() : psp::v35::Counters{};
    }]=])
v35_replace(_hpp [=[std::uint32_t vertex_address, std::uint32_t lo, std::uint32_t n, std::uint8_t *out);]=] [=[std::uint32_t vertex_address, std::uint32_t lo, std::uint32_t n, std::uint8_t *out, bool use_host_cache = true);]=])
v35_replace(_cpp [=[    if (linearSpaceFree() >= (16u<<20)) vertex_bytes_ = 1536u<<10;
    static_assert((1536u<<10)/28u < 65536u);]=] [=[    // Preserve the measured texture working set and >1 MiB linear reserve.
    // This expands by <768 KiB, without taking memory from the old arena.
    if (linearSpaceFree() >= (14u<<20)) vertex_bytes_ = psp::v35::expanded_bytes;
    static_assert(psp::v35::expanded_bytes/28u < 65536u);
    static_assert(offsetof(ShaderVertex,w)==36 && sizeof(ShaderVertex)==68);]=])
v35_replace(_cpp [=[    if (!arena_) throw std::bad_alloc{};
    {]=] [=[    if (!arena_) throw std::bad_alloc{};
    transient_vertex_bytes_ = vertex_bytes_;
    if (vertex_bytes_ == psp::v35::expanded_bytes) {
        resident_geometry_.reset(new(std::nothrow) psp::v35::ResidentGeometry);
        if (resident_geometry_) transient_vertex_bytes_ = psp::v35::transient_bytes;
    }
    {]=])
v35_replace(_cpp [=[    C3D_FrameBegin(0); // waits until the GPU finished the previous frame
    gpu_stats_.wait_ticks]=] [=[    C3D_FrameBegin(0); // waits until the GPU finished the previous frame
    if (resident_geometry_) resident_geometry_->begin_submission();
    gpu_stats_.wait_ticks]=])
v35_replace(_cpp [=[    if (index_used_ != 0u) GSPGPU_FlushDataCache(arena_ + vertex_bytes_, index_used_);]=] [=[    if (resident_geometry_) resident_geometry_->flush_dirty([this](std::uint32_t at,std::uint32_t size) {
        GSPGPU_FlushDataCache(arena_+at,size);
    });
    if (index_used_ != 0u) GSPGPU_FlushDataCache(arena_ + vertex_bytes_, index_used_);]=])
v35_replace(_cpp [=[    if (bytes > vertex_bytes_) return nullptr;
    std::uint32_t at = (arena_used_ + align - 1u) / align * align;
    if (at + bytes > vertex_bytes_) {]=] [=[    if (bytes > transient_vertex_bytes_) return nullptr;
    std::uint32_t at = (arena_used_ + align - 1u) / align * align;
    if (at + bytes > transient_vertex_bytes_) {]=])
v35_replace(_cpp [=[    if (batch_indices_.empty()) return;
    const auto count = static_cast<std::uint32_t>(batch_indices_.size());
    auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_used_); // room reserved when appending
    std::memcpy(dst, batch_indices_.data(), count * 2u);
    index_used_ += (count * 2u + 3u) & ~3u;
    batch_indices_.clear();]=] [=[    if (!batch_index_count_) return;
    const auto count = batch_index_count_;
    auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_used_); // indices already emitted here
    index_used_ += (count * 2u + 3u) & ~3u;
    batch_index_count_ = 0;]=])
v35_replace(_cpp [=[        index_used_ + static_cast<std::uint32_t>(batch_indices_.size()) * 2u + (count * 3u + 1u) * 2u <= kIndexBytes)]=] [=[        index_used_ + batch_index_count_ * 2u + (count * 3u + 1u) * 2u <= kIndexBytes)]=])
v35_replace(_cpp [=[        if (batch_active_ && index_used_ + static_cast<std::uint32_t>(batch_indices_.size()) * 2u + need > kIndexBytes) flush_batch();]=] [=[        if (batch_active_ && index_used_ + batch_index_count_ * 2u + need > kIndexBytes) flush_batch();]=])
v35_replace(_cpp [=[        sig_.resize(157u + bones);]=] [=[        // Unlit draws cannot observe any lighting register (material fallback
        // is baked into each vertex). Untextured draws cannot observe UV transforms.
        const bool lighting = on(regs,0x17);
        sig_.resize((lighting ? 157u : 78u) + bones);]=])
v35_replace(_cpp [=[            *out++ = r24(regs,r);
        auto append]=] [=[            *out++ = (!tex && r>=0x48u && r<=0x4Bu) ? 0u : r24(regs,r);
        auto append]=])
v35_replace(_cpp [=[        append(&regs.reg[0x17],5); append(&regs.reg[0x50],0x4B);]=] [=[        if (lighting) { append(&regs.reg[0x17],5); append(&regs.reg[0x50],0x4B); }
        else *out++=0u;]=])
v35_replace(_cpp [=[    if (n * stride > vertex_bytes_) { ++gpu_stats_.skipped_prims; return; }]=] [=[    if (n * stride > transient_vertex_bytes_) { ++gpu_stats_.skipped_prims; return; }]=])
v35_replace(_cpp [=[    // batch_indices_, so a size difference would underflow.
    std::uint32_t triangles = 0;
    auto tri = [this, &triangles](std::uint16_t a, std::uint16_t b, std::uint16_t c) {
        batch_indices_.push_back(a);
        batch_indices_.push_back(b);
        batch_indices_.push_back(c);
        ++triangles;
    };

    if (isize == 0u && layout.morphs <= 1u) {]=] [=[    // batch_index_count_, so a size difference would underflow.
    std::uint32_t triangles = 0;
    auto tri = [this, &triangles](std::uint16_t a, std::uint16_t b, std::uint16_t c) {
        auto *dst = reinterpret_cast<std::uint16_t *>(arena_ + vertex_bytes_ + index_used_) + batch_index_count_;
        dst[0]=a; dst[1]=b; dst[2]=c;
        batch_index_count_ += 3;
        ++triangles;
    };

    // Model vertices are already transformed/skinned by PICA200. Keep their
    // exact prepared bytes at a stable index across GPU submissions instead
    // of hashing and copying them into the transient VBO for every draw.
    std::uint32_t resident_offset=psp::v35::invalid;
    if (resident_geometry_ && vertex_cache_enabled_ && layout.morphs <= 1u && n <= psp::v35::max_vertices) {
        const std::uint32_t size=n*layout.size;
        const std::uint32_t addr=vertex_address+lo*layout.size;
        const auto* raw=size<=psp::v35::max_raw ? memory.raw_pointer(addr,size) : nullptr;
        if (raw) {
            const u64 fill_start=tick();
            resident_offset=resident_geometry_->get({addr,r24(regs,0x12),n,material,size},raw,arena_,stride,
                [&](std::uint8_t* dst) { fill_model_vertices(memory,regs,layout,vertex_address,lo,n,dst,false); });
            add(gpu_stats_.fill_ticks,fill_start,tick());
        }
    }
    if (resident_offset != psp::v35::invalid) {
        close_run();
        const auto first=resident_offset/stride;
        ge::append_triangles(prim,count,[&](std::uint32_t i) {
            return static_cast<std::uint16_t>(first+(isize ? index_at(i)-lo : i));
        },tri);
    } else if (isize == 0u && layout.morphs <= 1u) {]=])
v35_replace(_cpp [=[const std::uint32_t room = at < vertex_bytes_ ? (vertex_bytes_ - at) / stride : 0u;]=] [=[const std::uint32_t room = at < transient_vertex_bytes_ ? (transient_vertex_bytes_ - at) / stride : 0u;]=])
v35_replace(_cpp [=[std::uint32_t vertex_address, std::uint32_t lo, std::uint32_t n, std::uint8_t *out) {]=] [=[std::uint32_t vertex_address, std::uint32_t lo, std::uint32_t n, std::uint8_t *out, bool use_host_cache) {]=])
v35_replace(_cpp [=[const std::uint8_t *raw = vertex_cache_enabled_ && layout.morphs <= 1u ?]=] [=[const std::uint8_t *raw = use_host_cache && vertex_cache_enabled_ && layout.morphs <= 1u ?]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
