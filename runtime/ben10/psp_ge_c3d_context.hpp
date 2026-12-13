#pragma once
#include "poe_ge_citro3d.h"
#include "psp_ge_hle_types.hpp"
#include "psp_ge_performance.hpp"
#ifdef PSP_V25_SYNC
#include "psp_ge_v25.hpp"
#endif
#include "p3p3ds/ge/async_renderer.hpp"
#include <cstdio>
#include <deque>
#include <mutex>
#include <vector>
#include <utility>
namespace ben10 {
struct PspGeC3DStartupContext;
void psp_ge_c3d_write_calibration_report(std::FILE *out,const PspGeC3DStartupContext &context);
struct PspGePreparedBatch {
    std::uint64_t sequence{}, presentation_frame{};
    PoeGeState state{};
    std::vector<std::uint8_t> texture_rgba; // fallback for borrowed views
    std::shared_ptr<const std::vector<std::uint8_t>> texture_snapshot;
    const std::uint8_t *texture_data() const {
        return texture_snapshot ? texture_snapshot->data() : (texture_rgba.empty()?nullptr:texture_rgba.data());
    }
    std::uint16_t texture_width{}, texture_height{};
    std::uint64_t texture_hash{};
    std::vector<PoeGePipelineVertex> vertices;
};
struct PspGeC3DStartupContext {
    PoeGeC3DRenderer *renderer{};
    p3p3ds::ge::WorkerHooks ge_worker_hooks{};
    PspGePreparedBatch building_batch{};
    std::deque<PspGePreparedBatch> ready_batches;
    std::mutex batch_mutex;
    // The software GE renderer already writes the authoritative guest VRAM.
    // Bound optional native duplicate geometry per display interval.
    bool software_scanout_pending{};
#ifdef PSP_V25_SYNC
    v25::SelectiveSync v25_sync;
#ifdef PSP_GE_V28
    bool v28_preflight=true;
    std::uint64_t v28_preflight_rejects{};
#endif
#endif
    std::size_t queued_gpu_vertices{}, queued_gpu_texture_bytes{};
#ifdef PSP_GE_V20
    std::vector<std::shared_ptr<const std::vector<std::uint8_t>>> queued_gpu_texture_owners;
#else
    std::vector<const void*> queued_gpu_texture_owners;
#endif
    std::uint64_t software_scanout_fallbacks{};
    std::uint64_t fallback_vertices{}, fallback_batches{}, fallback_texture_budget{}, fallback_texture_unavailable{};
    std::uint64_t scanout_no_geometry{}, scanout_after_fallback{}, scanout_native_failure{};

    std::uint64_t next_batch_sequence{}, presentation_frame_id{}, last_presented_sequence{};
    std::uint64_t batch_sequence_gaps{};
    std::uint64_t batch_state_binds{},batch_state_reuse{},batch_state_bind_failures{};
    bool has_presented_sequence{};
    std::uint64_t v24_merged_draws{};
    std::uint64_t batches_published{}, batches_presented{}, batch_queue_high_water{};
    std::uint64_t ge_worker_busy_ticks{}, ge_worker_queue_wait_ticks{};
    bool ge_worker_active{};
    std::uint16_t target_width{400}, target_height{240};
    int depth_test{1};
    PspGePerformanceGovernor performance{};
    std::uint64_t draws{}, triangles_emitted{}, vertices_submitted{}, textured_draws{}, texture_hash_changes{}, depth_test_draws{}, scissored_draws{};
    std::uint64_t texture_shared_views{},texture_copied_views{},texture_bytes_avoided{},texture_bytes_copied{};
    std::uint64_t primitive_draws[7]{};
    std::uint64_t last_texture_hash{};
    std::uint16_t min_scissor_x{},min_scissor_y{},max_scissor_x{},max_scissor_y{};
    std::uint16_t min_near_z{0xFFFFu},max_far_z{};
    bool has_scissor_sample{},has_depth_sample{};
};
bool psp_ge_c3d_preflight(void *user, const p3p3ds::ge::GeRegisters &regs);
void psp_ge_c3d_present_prepared_batches(PspGeC3DStartupContext &context);
void psp_ge_c3d_hle_state_callback(void *user, psprecomp::GuestMemory &memory,
    const p3p3ds::ge::GeRegisters &registers, const PoeGeState &state,
    const PspGeHleTextureView &texture);
}

