# V38: extend exact GPU-resident vertices into the unused tail of V35's arena.
include("${BEN10_ROOT}/cmake/apply_psp_gpu_v36_patch.cmake")
function(v38_replace var old new)
  string(FIND "${${var}}" "${old}" pos)
  if(pos EQUAL -1)
    message(FATAL_ERROR "V38 GPU patch drift: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" result "${${var}}")
  set(${var} "${result}" PARENT_SCOPE)
endfunction()
v38_replace(_hpp [=[#include "psp_texture_identity_v36.hpp"]=] [=[#include "psp_texture_identity_v36.hpp"
#include "psp_gpu_geometry_v38.hpp"]=])
v38_replace(_hpp [=[    std::unique_ptr<psp::v35::ResidentGeometry> resident_geometry_;]=] [=[    std::unique_ptr<psp::v35::ResidentGeometry> resident_geometry_;
    std::unique_ptr<psp::v38::LargeGeometry> large_geometry_;]=])
v38_replace(_hpp [=[    std::uint64_t unlit_batches() const { return unlit_batches_; }]=] [=[    std::uint64_t unlit_batches() const { return unlit_batches_; }
    psp::v38::Stats large_geometry_stats() const {
        return large_geometry_ ? large_geometry_->stats() : psp::v38::Stats{};
    }]=])
v38_replace(_cpp [=[        if (resident_geometry_) transient_vertex_bytes_ = psp::v35::transient_bytes;]=] [=[        if (resident_geometry_) {
            transient_vertex_bytes_ = psp::v35::transient_bytes;
            large_geometry_.reset(new(std::nothrow) psp::v38::LargeGeometry);
        }]=])
v38_replace(_cpp [=[    if (resident_geometry_) resident_geometry_->begin_submission();]=] [=[    if (resident_geometry_) resident_geometry_->begin_submission();
#ifdef PSP_GE_V55
    if (large_geometry_) large_geometry_->begin_submission(arena_);
#else
    if (large_geometry_) large_geometry_->begin_submission();
#endif
]=])
v38_replace(_cpp [=[    if (resident_geometry_) resident_geometry_->flush_dirty([this](std::uint32_t at,std::uint32_t size) {
        GSPGPU_FlushDataCache(arena_+at,size);
    });]=] [=[    if (resident_geometry_) resident_geometry_->flush_dirty([this](std::uint32_t at,std::uint32_t size) {
        GSPGPU_FlushDataCache(arena_+at,size);
    });
    if (large_geometry_) large_geometry_->flush_dirty([this](std::uint32_t at,std::uint32_t size) {
        GSPGPU_FlushDataCache(arena_+at,size);
    });]=])
v38_replace(_cpp [=[    if (resident_offset != psp::v35::invalid) {]=] [=[    if (resident_offset==psp::v35::invalid && large_geometry_ && vertex_cache_enabled_ &&
        layout.morphs<=1u && n>psp::v35::max_vertices) {
        const auto size=n*layout.size;
        const auto addr=vertex_address+lo*layout.size;
        const auto* raw=(size<=psp::v38::max_raw && n<=psp::v38::max_vertices)
            ? memory.raw_pointer(addr,size) : nullptr;
        const u64 fill_start=tick();
        resident_offset=large_geometry_->get({addr,r24(regs,0x12),n,material,size},raw,arena_,stride,
            [&](std::uint8_t* dst) { fill_model_vertices(memory,regs,layout,vertex_address,lo,n,dst,false); });
        add(gpu_stats_.fill_ticks,fill_start,tick());
    }
    if (resident_offset != psp::v35::invalid) {]=])
file(WRITE "${_v31_dir}/gpu_renderer.cpp" "${_cpp}")
file(WRITE "${_v31_dir}/gpu_renderer.hpp" "${_hpp}")
