#pragma once
#include "poe_ge_citro3d.h"
#include "psp_ge_hle_types.hpp"
#include "psp_ge_performance.hpp"
#include <cstdio>
namespace ben10 {
struct PspGeC3DStartupContext;
void psp_ge_c3d_write_calibration_report(std::FILE *out,const PspGeC3DStartupContext &context);
struct PspGeC3DStartupContext {
    PoeGeC3DRenderer *renderer{};
    std::uint16_t target_width{400}, target_height{240};
    int depth_test{1};
    PspGePerformanceGovernor performance{};
    std::uint64_t draws{}, triangles_emitted{}, vertices_submitted{}, textured_draws{}, texture_hash_changes{}, depth_test_draws{}, scissored_draws{};
    std::uint64_t primitive_draws[7]{};
    std::uint64_t last_texture_hash{};
    std::uint16_t min_scissor_x{},min_scissor_y{},max_scissor_x{},max_scissor_y{};
    std::uint16_t min_near_z{0xFFFFu},max_far_z{};
    bool has_scissor_sample{},has_depth_sample{};
};
void psp_ge_c3d_hle_state_callback(void *user, psprecomp::GuestMemory &memory,
    const p3p3ds::ge::GeRegisters &registers, const PoeGeState &state,
    const PspGeHleTextureView &texture);
}
