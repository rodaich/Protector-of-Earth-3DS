#include "psp_ge_hle_renderer.hpp"
#include "p3p3ds/ge/geometry.hpp"
#include "psprecomp/guest_memory.hpp"
#include <algorithm>
#include <cstring>
#include <memory>
namespace ben10 {
namespace {
class PspGeHleRenderer final : public p3p3ds::ge::GeRenderer {
public:
    PspGeHleRenderer(PoeGePipelineTriangleFn sink, void *sink_user,
                     PspGeHleStateCallback state_cb, void *state_user)
        : sink_(sink), sink_user_(sink_user), state_callback_(state_cb),
          state_user_(state_user) {}
    void draw(psprecomp::GuestMemory &memory, const p3p3ds::ge::GeRegisters &regs,
              p3p3ds::ge::Prim prim, std::uint32_t count,
              std::uint32_t vertex_address, std::uint32_t index_address) override {
        // Keep PSP-visible EDRAM correct for render-to-texture/readback while
        // forwarding the same decoded scene to the 3DS PICA200 sink.
        software_.draw(memory, regs, prim, count, vertex_address, index_address);
        if (!sink_ || count < 3u) return;
        if (state_callback_) state_callback_(state_user_, memory, regs);
        p3p3ds::ge::decode_screen_vertices(memory, regs, count, vertex_address,
                                            index_address, vertices_);
        auto emit = [&](std::uint32_t ia, std::uint32_t ib, std::uint32_t ic) {
            if (ia >= vertices_.size() || ib >= vertices_.size() || ic >= vertices_.size()) return;
            const auto &a = vertices_[ia]; const auto &b = vertices_[ib]; const auto &c = vertices_[ic];
            if (a.clipped || b.clipped || c.clipped) return;
            const auto va = convert(a), vb = convert(b), vc = convert(c);
            sink_(sink_user_, &va, &vb, &vc);
            ++stats_.triangles;
        };
        switch (prim) {
        case p3p3ds::ge::Prim::Triangles:
            for (std::uint32_t i=0; i+2u<count; i+=3u) emit(i,i+1u,i+2u);
            break;
        case p3p3ds::ge::Prim::TriangleStrip:
            for (std::uint32_t i=2; i<count; ++i) {
                if (i&1u) emit(i-1u,i-2u,i); else emit(i-2u,i-1u,i);
            }
            break;
        case p3p3ds::ge::Prim::TriangleFan:
            for (std::uint32_t i=2; i<count; ++i) emit(0,i-1u,i);
            break;
        default: break;
        }
    }
    void transfer(psprecomp::GuestMemory &memory,
                  const p3p3ds::ge::GeRegisters &regs) override {
        software_.transfer(memory, regs);
    }
    void sync() override { software_.sync(); }
    void drain() override { software_.drain(); }
    const p3p3ds::ge::DrawStats &stats() const override { return software_.stats(); }
private:
    static PoeGePipelineVertex convert(const p3p3ds::ge::ScreenVertex &v) {
        PoeGePipelineVertex out{};
        out.transformed.screen[0]=v.x; out.transformed.screen[1]=v.y; out.transformed.screen[2]=v.z;
        out.transformed.ndc[0]=v.x/240.0f-1.0f;
        out.transformed.ndc[1]=1.0f-v.y/136.0f;
        out.transformed.ndc[2]=1.0f-2.0f*(v.z/65535.0f);
        out.transformed.clip[3]=v.w;
        out.texcoord.u=v.u; out.texcoord.v=v.v;
        out.color.r=v.color[0]; out.color.g=v.color[1];
        out.color.b=v.color[2]; out.color.a=v.color[3];
        return out;
    }
    p3p3ds::ge::SoftwareRenderer software_;
    PoeGePipelineTriangleFn sink_{};
    void *sink_user_{};
    PspGeHleStateCallback state_callback_{};
    void *state_user_{};
    std::vector<p3p3ds::ge::ScreenVertex> vertices_;
    p3p3ds::ge::DrawStats stats_{};
};
}
void install_psp_ge_hle_renderer(p3p3ds::KernelState &kernel,
    PoeGePipelineTriangleFn sink, void *sink_user,
    PspGeHleStateCallback state_callback, void *state_user) {
    if (!sink) return;
    kernel.ge().set_renderer(std::make_unique<PspGeHleRenderer>(
        sink, sink_user, state_callback, state_user));
}
}
