#pragma once
#include "poe_ge_citro3d.h"
#include "psp_ge_hle_types.hpp"
namespace ben10 {
struct PspGeC3DStartupContext {
    PoeGeC3DRenderer *renderer{};
    std::uint16_t target_width{400}, target_height{240};
    int depth_test{1};
};
void psp_ge_c3d_hle_state_callback(void *user, psprecomp::GuestMemory &memory,
    const p3p3ds::ge::GeRegisters &registers, const PoeGeState &state,
    const PspGeHleTextureView &texture);
}
