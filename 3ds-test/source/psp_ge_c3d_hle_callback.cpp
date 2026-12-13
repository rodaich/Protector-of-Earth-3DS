#include "psp_ge_c3d_startup.hpp"
#include "poe_ge_citro3d.h"
#ifdef PSP_V25_SYNC
#include "p3p3ds/ge/geometry.hpp"
#endif
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
namespace ben10 {
#ifdef PSP_GENERIC_ISO_LAUNCHER
namespace {
constexpr std::size_t kMaxQueuedGpuVertices = 16384;
#ifdef PSP_GE_V18
constexpr std::size_t kMaxQueuedGpuBatches = 256;
#else
constexpr std::size_t kMaxQueuedGpuBatches = 128;
#endif
constexpr std::size_t kMaxQueuedGpuTextureBytes = 3u << 20;
void fall_back_to_guest_scanout(PspGeC3DStartupContext &context) {
    // Do not render a partial native frame. SoftwareRenderer has already
    // processed each draw into guest VRAM before invoking these callbacks.
    std::lock_guard<std::mutex> lock(context.batch_mutex);
    context.ready_batches.clear();
    context.building_batch = PspGePreparedBatch{};
    context.software_scanout_pending = true;
#ifdef PSP_GE_V20
    context.queued_gpu_texture_owners.clear();
    context.queued_gpu_texture_bytes=0;
    context.queued_gpu_vertices=0;
#endif
    ++context.software_scanout_fallbacks;
}
}
#endif
void psp_ge_c3d_triangle_sink(void *user,const PoeGePipelineVertex *a,const PoeGePipelineVertex *b,const PoeGePipelineVertex *c) {
    auto *context=static_cast<PspGeC3DStartupContext *>(user);
    if(!context || !a || !b || !c)return;
#ifdef PSP_GENERIC_ISO_LAUNCHER
    if (context->software_scanout_pending) return;
    if (context->queued_gpu_vertices + 3u > kMaxQueuedGpuVertices) {
        ++context->fallback_vertices;
        fall_back_to_guest_scanout(*context);
        return;
    }
#ifdef PSP_GE_V20
    if(context->building_batch.vertices.empty()) {
        const auto &batch=context->building_batch;
        const auto &owner=batch.texture_snapshot;
        auto &owners=context->queued_gpu_texture_owners;
        const bool seen=owner && std::find(owners.begin(),owners.end(),owner)!=owners.end();
        const auto charge=owner ? (seen?0u:owner->size()) : batch.texture_rgba.size();
        if(charge>kMaxQueuedGpuTextureBytes-context->queued_gpu_texture_bytes) {
            ++context->fallback_texture_budget;
            fall_back_to_guest_scanout(*context); return;
        }
        context->queued_gpu_texture_bytes+=charge;
        if(owner && !seen) owners.push_back(owner);
    }
#endif
    context->queued_gpu_vertices += 3u;
#endif
    auto &vertices=context->building_batch.vertices;
    vertices.push_back(*a); vertices.push_back(*b); vertices.push_back(*c);
    ++context->triangles_emitted;
    context->vertices_submitted+=3u;
}
#if defined(PSP_GE_V28) && defined(PSP_V25_SYNC)
bool psp_ge_c3d_preflight(void *user,const p3p3ds::ge::GeRegisters &regs) {
    auto &c=*static_cast<PspGeC3DStartupContext *>(user);
    if(!c.v28_preflight || !c.v25_sync.enabled) return true;
    const auto color=0x04000000u|((regs.reg[0x9C]&0xFFFFF0u)|(((regs.reg[0x9D]>>16)&0xffu)<<24));
    // Only reject a second, incompatible target after a real first target
    // was observed. The original callback still performs observation.
    if(c.v25_sync.would_mix({color,regs.reg[0x9D]&0x7FCu,regs.reg[0xD2]&3u})) {
        c.v25_sync.observe({color,regs.reg[0x9D]&0x7FCu,regs.reg[0xD2]&3u});
        ++c.v28_preflight_rejects;
        fall_back_to_guest_scanout(c);
        return false;
    }
    return true;
}
#endif
static bool same_render_state(const PoeGeState &,const PoeGeState &);
void psp_ge_c3d_hle_state_callback(void *user, psprecomp::GuestMemory &,
    const p3p3ds::ge::GeRegisters &regs, const PoeGeState &state,
    const PspGeHleTextureView &texture) {
    auto *context=static_cast<PspGeC3DStartupContext *>(user);
    if(!context)return;
#ifdef PSP_V25_SYNC
    if(context->v25_sync.enabled) {
        const auto color=0x04000000u|((regs.reg[0x9C]&0xFFFFF0u)|(((regs.reg[0x9D]>>16)&0xffu)<<24));
        if(!context->v25_sync.observe({color,regs.reg[0x9D]&0x7FCu,regs.reg[0xD2]&3u})) {
            fall_back_to_guest_scanout(*context);return;
        }
    }
#else
    (void)regs;
#endif
    bool coalesce=false;
#if defined(PSP_V24_AUDIT) && defined(PSP_GE_V20)
    const auto &previous=context->building_batch;
    // Only a shared immutable texture or two genuinely untextured draws.
    // Keep clear operations separate; preserve triangle order and budgets.
    const bool same_source=(!texture.valid&&!previous.texture_data()) ||
        (texture.valid && texture.owner && previous.texture_snapshot==texture.owner &&
         texture.rgba==texture.owner->data() && texture.size==texture.owner->size() &&
         previous.texture_width==texture.width && previous.texture_height==texture.height &&
         previous.texture_hash==texture.hash);
    coalesce=!previous.vertices.empty() && !texture.native_unavailable &&
        same_source && same_render_state(previous.state,state);
#endif
#ifdef PSP_GENERIC_ISO_LAUNCHER
    if (context->software_scanout_pending) return;
    if (texture.native_unavailable) {
        ++context->fallback_texture_unavailable;
        fall_back_to_guest_scanout(*context);
        return;
    }
    // Shared immutable textures are charged once; borrowed textures are
    // copied by this callback and therefore charged on each use.
#ifndef PSP_GE_V20
    const void *owner = texture.owner ? texture.owner.get() : nullptr;
    const auto &owners = context->queued_gpu_texture_owners;
    const bool seen = owner && std::find(owners.begin(), owners.end(), owner) != owners.end();
    const std::size_t charge = texture.valid && !seen ? texture.size : 0;
    if (context->ready_batches.size() >= kMaxQueuedGpuBatches ||
        charge > kMaxQueuedGpuTextureBytes - context->queued_gpu_texture_bytes) {
        if(context->ready_batches.size() >= kMaxQueuedGpuBatches) ++context->fallback_batches;
        else ++context->fallback_texture_budget;
        fall_back_to_guest_scanout(*context);
        return;
    }
    context->queued_gpu_texture_bytes += charge;
    if (texture.valid && owner && !seen) context->queued_gpu_texture_owners.push_back(owner);
#else
    if(!coalesce && context->ready_batches.size()>=kMaxQueuedGpuBatches) {
        ++context->fallback_batches;
        fall_back_to_guest_scanout(*context); return;
    }
    if(texture.valid && texture.size>kMaxQueuedGpuTextureBytes) {
        ++context->fallback_texture_budget;
        fall_back_to_guest_scanout(*context); return;
    }
#endif
#endif
    auto &building=context->building_batch;
    if(coalesce) {
#ifdef PSP_GE_V24
        ++context->v24_merged_draws;
#endif
    } else {
    if(!building.vertices.empty()) {
        building.sequence=context->next_batch_sequence++;
        std::lock_guard<std::mutex> lock(context->batch_mutex);
        context->ready_batches.push_back(std::move(building));
        ++context->batches_published;
        context->batch_queue_high_water=std::max<std::uint64_t>(
            context->batch_queue_high_water,context->ready_batches.size());
    }
    /* Even an empty/clipped preceding primitive owns state. Clear it before
     * assigning the next primitive; otherwise a texture can leak into an
     * unrelated untextured draw when no vertices were emitted. */
    building=PspGePreparedBatch{};
    building.state=state;
    if(texture.valid && texture.rgba && texture.size) {
        if(texture.owner && texture.owner->data()==texture.rgba && texture.owner->size()==texture.size) {
            building.texture_snapshot=texture.owner;
            ++context->texture_shared_views;
            context->texture_bytes_avoided+=texture.size;
        } else {
            // Third-party/diagnostic callers can still provide a borrowed buffer.
            building.texture_rgba.assign(texture.rgba,texture.rgba+texture.size);
            ++context->texture_copied_views;
            context->texture_bytes_copied+=texture.size;
        }
        building.texture_width=texture.width;
        building.texture_height=texture.height;
        building.texture_hash=texture.hash;
    }
    }
    ++context->draws;
    if(texture.valid) {
        ++context->textured_draws;
        if(texture.hash!=context->last_texture_hash) {
            ++context->texture_hash_changes; context->last_texture_hash=texture.hash;
        }
    }
    if(state.has_primitive && state.primitive_type<7u) ++context->primitive_draws[state.primitive_type];
    if(state.depth_test_enabled) ++context->depth_test_draws;
    if(state.scissor_valid) {
        ++context->scissored_draws;
        if(!context->has_scissor_sample) {
            context->min_scissor_x=state.scissor_x1; context->min_scissor_y=state.scissor_y1;
            context->max_scissor_x=state.scissor_x2; context->max_scissor_y=state.scissor_y2;
            context->has_scissor_sample=true;
        } else {
            if(state.scissor_x1<context->min_scissor_x)context->min_scissor_x=state.scissor_x1;
            if(state.scissor_y1<context->min_scissor_y)context->min_scissor_y=state.scissor_y1;
            if(state.scissor_x2>context->max_scissor_x)context->max_scissor_x=state.scissor_x2;
            if(state.scissor_y2>context->max_scissor_y)context->max_scissor_y=state.scissor_y2;
        }
    }
    if(state.depth_range_valid) {
        if(!context->has_depth_sample) {
            context->min_near_z=state.near_z; context->max_far_z=state.far_z;
            context->has_depth_sample=true;
        } else {
            if(state.near_z<context->min_near_z)context->min_near_z=state.near_z;
            if(state.far_z>context->max_far_z)context->max_far_z=state.far_z;
        }
    }
}
// Only coalesce consecutive triangle streams with identical effective state.
// Source addresses/counts have already been consumed by vertex decoding.
// Everything else is compared conservatively; different padding may prevent
// a merge but cannot make different render fields compare equal.
static bool same_render_state(const PoeGeState &a,const PoeGeState &b) {
    if(a.clear_mode||b.clear_mode)return false;
    PoeGeState x,y;
    std::memcpy(&x,&a,sizeof x);std::memcpy(&y,&b,sizeof y);
    x.vertex_address=y.vertex_address=0;
    x.index_address=y.index_address=0;
    x.primitive_type=y.primitive_type=0;
    x.primitive_count=y.primitive_count=0;
    x.has_vertex_address=y.has_vertex_address=0;
    x.has_index_address=y.has_index_address=0;
    x.has_primitive=y.has_primitive=0;
    return std::memcmp(&x,&y,sizeof x)==0;
}
static bool same_texture(const PspGePreparedBatch &a,const PspGePreparedBatch &b) {
    if(!a.texture_data()&&!b.texture_data())return true;
    // Borrowed buffers have independently owned copies; avoid trusting their
    // caller-provided hash alone. Shared immutable snapshots identify bytes.
    return a.texture_snapshot && a.texture_snapshot==b.texture_snapshot
        && a.texture_width==b.texture_width && a.texture_height==b.texture_height
        && a.texture_hash==b.texture_hash;
}
void psp_ge_c3d_present_prepared_batches(PspGeC3DStartupContext &context) {
    auto &building=context.building_batch;
    if(!building.vertices.empty()) {
        building.sequence=context.next_batch_sequence++;
        std::lock_guard<std::mutex> lock(context.batch_mutex);
        context.ready_batches.push_back(std::move(building));
        ++context.batches_published;
        context.batch_queue_high_water=std::max<std::uint64_t>(
            context.batch_queue_high_water,context.ready_batches.size());
        building=PspGePreparedBatch{};
    }
    std::deque<PspGePreparedBatch> ready;
    {
        std::lock_guard<std::mutex> lock(context.batch_mutex);
        ready.swap(context.ready_batches);
    }
    ++context.presentation_frame_id;
    const PspGePreparedBatch *previous=nullptr;
    int previous_mode=0;
    for(auto &batch:ready) {
        batch.presentation_frame=context.presentation_frame_id;
        const bool gap=context.has_presented_sequence &&
                       batch.sequence!=context.last_presented_sequence+1u;
        if(gap)++context.batch_sequence_gaps;
        context.last_presented_sequence=batch.sequence;
        context.has_presented_sequence=true;
        const int mode=context.performance.performance_mode()?1:0;
        if(!gap && previous && previous_mode==mode &&
           same_render_state(previous->state,batch.state) && same_texture(*previous,batch)) {
            ++context.batch_state_reuse;
            // Do not flush: triangles are appended to the same VBO slice in order.
            previous=&batch;
        } else {
            ++context.batch_state_binds;
            poe_ge_c3d_set_performance_mode(context.renderer,mode);
            const int bound=poe_ge_c3d_bind_psp_texture(context.renderer,
                batch.texture_data(),batch.texture_width,batch.texture_height,batch.texture_hash,
                &batch.state,context.target_width,context.target_height,context.depth_test);
            // Failed binds retain no reusable state; allow the next batch to retry.
            previous=bound?&batch:nullptr;previous_mode=mode;
            if(!bound)++context.batch_state_bind_failures;
        }
        for(std::size_t i=0;i+2u<batch.vertices.size();i+=3u)
            poe_ge_c3d_emit_triangle(context.renderer,&batch.vertices[i],
                &batch.vertices[i+1u],&batch.vertices[i+2u]);
        ++context.batches_presented;
    }
}
void psp_ge_c3d_write_calibration_report(std::FILE *out,const PspGeC3DStartupContext &c) {
    if(!out)return;
    std::fprintf(out,"target_fps=60\nminimum_fps=30\nestimated_fps=%.2f\nlast_frame_interval_ms=%.2f\nmeasured_frames=%llu\nperformance_mode=%u\nbelow_minimum=%u\n",
        c.performance.estimated_fps(),c.performance.last_frame_ms(),
        (unsigned long long)c.performance.measured_frames(),c.performance.performance_mode()?1u:0u,
        c.performance.below_minimum()?1u:0u);
    std::fprintf(out,"draws=%llu\\ntriangles_emitted=%llu\\nvertices_submitted=%llu\\ntextured_draws=%llu\\ntexture_hash_changes=%llu\\ndepth_test_draws=%llu\\nscissored_draws=%llu\\n",
        (unsigned long long)c.draws,(unsigned long long)c.triangles_emitted,
        (unsigned long long)c.vertices_submitted,(unsigned long long)c.textured_draws,
        (unsigned long long)c.texture_hash_changes,(unsigned long long)c.depth_test_draws,
        (unsigned long long)c.scissored_draws);
    std::fprintf(out,"prim_points=%llu\nprim_lines=%llu\nprim_line_strip=%llu\nprim_triangles=%llu\nprim_triangle_strip=%llu\nprim_triangle_fan=%llu\nprim_sprites=%llu\n",
        (unsigned long long)c.primitive_draws[0],(unsigned long long)c.primitive_draws[1],
        (unsigned long long)c.primitive_draws[2],(unsigned long long)c.primitive_draws[3],
        (unsigned long long)c.primitive_draws[4],(unsigned long long)c.primitive_draws[5],
        (unsigned long long)c.primitive_draws[6]);
    std::fprintf(out,"texture_shared_views=%llu\ntexture_copied_views=%llu\ntexture_bytes_avoided=%llu\ntexture_bytes_copied=%llu\n",
        (unsigned long long)c.texture_shared_views,(unsigned long long)c.texture_copied_views,
        (unsigned long long)c.texture_bytes_avoided,(unsigned long long)c.texture_bytes_copied);
    std::fprintf(out,"software_scanout_fallbacks=%llu\n",(unsigned long long)c.software_scanout_fallbacks);
    std::fprintf(out,"batch_state_binds=%llu\nbatch_state_reuse=%llu\nbatch_state_bind_failures=%llu\n",
        (unsigned long long)c.batch_state_binds,(unsigned long long)c.batch_state_reuse,
        (unsigned long long)c.batch_state_bind_failures);
    if(c.renderer)std::fprintf(out,"gpu_texture_hits=%llu\ngpu_texture_uploads=%llu\ngpu_texture_evictions=%llu\ngpu_texture_failures=%llu\n",
        (unsigned long long)c.renderer->texture_cache_hits,(unsigned long long)c.renderer->texture_uploads,
        (unsigned long long)c.renderer->texture_evictions,(unsigned long long)c.renderer->texture_failures);
    if(c.has_scissor_sample)std::fprintf(out,"scissor_bounds=%u,%u-%u,%u\n",c.min_scissor_x,c.min_scissor_y,c.max_scissor_x,c.max_scissor_y);
    if(c.has_depth_sample)std::fprintf(out,"near_z_min=%u\nfar_z_max=%u\n",c.min_near_z,c.max_far_z);
}
}

