#pragma once
#include "psp_scanout.h"
#ifdef PSP_GE_V22
#include "psp_performance_v22.hpp"
#endif
#include "psp_ge_c3d_context.hpp"
#include "p3p3ds/hle/display.hpp"
#include <span>
namespace ben10 {
enum class PspPresentationResult { gpu, scanout, preserved, retry };
/* On the main thread only, after fencing and draining the guest GE worker.
 * No idle Citro3D command list remains open across guest VBlanks. */
struct PspDisplayPresenter {
    std::uint64_t gpu_frames{},scanout_frames{},preserved_frames{},begin_failures{},empty_gpu_frames{};
#ifdef PSP_V25_SYNC
    bool gpu_fence_pending=true;
    std::uint64_t gpu_fences{},gpu_fences_avoided{};
#endif
#ifdef PSP_GE_V22
    v22::ScanoutMemo scanout_memo;
    std::uint64_t duplicate_scanouts{},duplicate_scanout_bytes{};
#endif
    template<class Memory>
    PspPresentationResult present(PspGeC3DStartupContext &context,C3D_RenderTarget *target,
        Memory &memory,const p3p3ds::hle::DisplayFramebufInfo &info,uint32_t clear_color) {
#ifdef PSP_V24_AUDIT
        typename Memory::V24Scope audit_scope(memory,2);
#endif
        // After fencing/draining GE, retire the previous interval's budget.
        // An overflow discarded all native batches; scan out real guest VRAM.
        const bool fell_back=context.software_scanout_pending;
        context.queued_gpu_vertices=0;
        context.queued_gpu_texture_bytes=0;
        context.queued_gpu_texture_owners.clear();
        context.software_scanout_pending=false;
        bool pending=false;
        {
            std::lock_guard<std::mutex> lock(context.batch_mutex);
            pending=!context.ready_batches.empty()||!context.building_batch.vertices.empty();
        }
#ifdef PSP_V25_SYNC
        const bool valid_descriptor=info.active&&info.topaddr&&info.mode==0&&info.width==480&&info.height==272&&
            info.bufferwidth>=480&&info.bufferwidth<=2048&&info.bufferwidth%64==0&&
            info.pixelformat>=0&&info.pixelformat<=3&&(info.topaddr&15u)==0;
        const bool valid_backing=valid_descriptor&&memory.contains(info.topaddr,
            static_cast<std::size_t>(info.bufferwidth)*272u*(info.pixelformat==3?4u:2u));
        const bool mismatch=pending&&valid_backing&&context.v25_sync.reject({info.topaddr,
            static_cast<std::uint32_t>(info.bufferwidth),static_cast<std::uint32_t>(info.pixelformat)});
        if(mismatch) {
            std::lock_guard<std::mutex> lock(context.batch_mutex);
            context.ready_batches.clear();context.building_batch=PspGePreparedBatch{};pending=false;
        }
#endif
        if(pending && context.renderer && target) {
#ifdef PSP_GE_V22
            // A native attempt can replace the previous front buffer.
            scanout_memo.invalidate();
#endif
            if(!poe_ge_c3d_begin_frame(context.renderer,target)){
                ++begin_failures;return PspPresentationResult::retry;
            }
#ifdef PSP_V25_SYNC
            gpu_fence_pending=true;
#endif
            C3D_RenderTargetClear(target,C3D_CLEAR_ALL,clear_color,0);
            const auto old_texture_failures=context.renderer->texture_failures;
            const auto old_overflow=context.renderer->vbo_overflow_triangles;
            psp_ge_c3d_present_prepared_batches(context);
            const bool rendered=poe_ge_c3d_end_frame(context.renderer)!=0;
            if(rendered && context.renderer->texture_failures==old_texture_failures &&
                context.renderer->vbo_overflow_triangles==old_overflow){
                #ifdef PSP_V25_SYNC
                context.v25_sync.interval_done(false,false);
#endif
                ++gpu_frames;return PspPresentationResult::gpu;
            }
            // If a bounded native cache/VBO failed, present the complete
            // guest EDRAM instead of keeping a partial native frame.
            if(!rendered) C3D_FrameEnd(0);
            ++empty_gpu_frames;
        }
        // CPU-written display buffers and decoded video frames have no GE
        // geometry. Use only a valid active guest display descriptor; if
        // it is absent or malformed retain the previously presented image.
        if(!info.active||!info.topaddr||info.mode!=0||info.width!=480||info.height!=272||
           info.bufferwidth<480||info.bufferwidth>2048||info.bufferwidth%64||
           info.pixelformat<0||info.pixelformat>3||(info.topaddr&15u)){
            #ifdef PSP_V25_SYNC
            context.v25_sync.interval_done(false,false);
#endif
            ++preserved_frames;return PspPresentationResult::preserved;
        }
        const std::size_t bytes=static_cast<std::size_t>(info.bufferwidth)*272u*
            (info.pixelformat==3?4u:2u);
        if(!memory.contains(info.topaddr,bytes)){
            #ifdef PSP_V25_SYNC
            context.v25_sync.interval_done(false,false);
#endif
            ++preserved_frames;return PspPresentationResult::preserved;
        }
        std::vector<std::uint8_t> fallback;
        const auto *src=memory.raw_pointer(info.topaddr,bytes);
        if(!src){
            fallback.resize(bytes);memory.copy_out(info.topaddr,std::span<std::uint8_t>(fallback));
            src=fallback.data();
        }
#ifdef PSP_GE_V22
        if(scanout_memo.same(src,bytes,info.bufferwidth,info.pixelformat)){
            ++duplicate_scanouts;duplicate_scanout_bytes+=400u*240u*3u;
#ifdef PSP_V25_SYNC
            context.v25_sync.interval_done(true,fell_back||mismatch);
#endif
            ++preserved_frames;return PspPresentationResult::preserved;
        }
#endif
        // Never write a native framebuffer while a preceding GPU transfer
        // can still be using it.
        if(context.renderer) {
#ifdef PSP_V25_SYNC
            if(!context.v25_sync.enabled || gpu_fence_pending) {
                C3D_FrameSync();gpu_fence_pending=false;++gpu_fences;
            } else ++gpu_fences_avoided;
#else
            C3D_FrameSync();
#endif
        }
        u16 w=0,h=0;auto *fb=gfxGetFramebuffer(GFX_TOP,GFX_LEFT,&w,&h);
        if(w!=240||h!=400||!psp_scanout(src,bytes,info.bufferwidth,info.pixelformat,fb,400u*240u*3u)){
            #ifdef PSP_V25_SYNC
            context.v25_sync.interval_done(false,false);
#endif
            ++preserved_frames;return PspPresentationResult::preserved;
        }
        // Do not swap the bottom screen's independent console.
        GSPGPU_FlushDataCache(fb,400u*240u*3u);
        gfxScreenSwapBuffers(GFX_TOP,false);
        if(fell_back) ++context.scanout_after_fallback;
        else if(pending) ++context.scanout_native_failure;
        else ++context.scanout_no_geometry;
#ifdef PSP_GE_V22
        scanout_memo.remember(src,bytes,info.bufferwidth,info.pixelformat);
#endif
#ifdef PSP_V25_SYNC
        context.v25_sync.interval_done(true,fell_back||mismatch);
#endif
        ++scanout_frames;return PspPresentationResult::scanout;
    }
};
}

