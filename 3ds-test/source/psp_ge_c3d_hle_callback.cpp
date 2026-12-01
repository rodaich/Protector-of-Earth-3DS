#include "psp_ge_hle_types.hpp"
#include "poe_ge_citro3d.h"
#include <cstdint>
namespace ben10 {
struct PspGeC3DStartupContext {
    PoeGeC3DRenderer *renderer;
    std::uint16_t target_width,target_height;
    int depth_test;
};
void psp_ge_c3d_hle_state_callback(void *user, psprecomp::GuestMemory &,
    const p3p3ds::ge::GeRegisters &, const PoeGeState &state,
    const PspGeHleTextureView &texture) {
    auto *context=static_cast<PspGeC3DStartupContext *>(user);
    if(!context || !context->renderer)return;
    poe_ge_c3d_bind_psp_texture(context->renderer,
        texture.valid?texture.rgba:nullptr,
        texture.valid?texture.width:0,texture.valid?texture.height:0,
        texture.valid?texture.hash:0,&state,
        context->target_width,context->target_height,context->depth_test);
}
}
