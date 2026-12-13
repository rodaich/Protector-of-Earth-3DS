#include "psp_ge_hle_renderer.hpp"
#include "p3p3ds/ge/geometry.hpp"
#include "poe_ge_float.h"
#include "poe_ge_texture.h"
#include "psprecomp/guest_memory.hpp"
#include <algorithm>
#include <array>
#include <cstring>
#include <span>
#include <cmath>
#include <memory>
#include <new>
#include <cstdio>
#include <chrono>
#include "psp_ge_fast_reject.hpp"
#include "psp_ge_texture_v20.hpp"
namespace ben10 {
namespace {
GeV5Stats v5_stats{};
#ifdef PSP_GPU_FIRST_V5
using GeClock=std::chrono::steady_clock;
struct GeTimer {
    std::uint64_t &us; GeClock::time_point start=GeClock::now();
    ~GeTimer(){ us+=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(GeClock::now()-start).count()); }
};
#endif
void hle_checkpoint(const char *stage, const char *detail) {
    if (FILE *file = std::fopen("sdmc:/3ds/ben10/boot-report.txt", "a")) {
        std::fprintf(file, "stage=%s\ndetail=%s\n", stage, detail);
        std::fclose(file);
    }
}
class PspGeHleTextureCache {
public:
    PspGeHleTextureView update(psprecomp::GuestMemory &memory,
                               const p3p3ds::ge::GeRegisters &regs,
                               const PoeGeState &state) {
        PspGeHleTextureView view{};
        const auto layout=p3p3ds::ge::vertex_layout(regs.reg[0x12]);
        if (!p3p3ds::ge::draw_is_textured(regs,layout)) return view;
        view.native_unavailable=true;
        const auto info=p3p3ds::ge::texture_info(regs);
        const std::uint32_t w=info.width,h=info.height,bw=info.stride?info.stride:info.width;
        const std::uint8_t fmt=static_cast<std::uint8_t>(info.format);
        if (!w || !h || w>1024u || h>1024u || bw<w || fmt>10u) { return view; }
        // Reject oversized decoded textures before hashing or copying their source.
        if(static_cast<std::size_t>(w)*h*4u>budget_) return view;
        const std::size_t blocks_y=(h+3u)/4u;
        std::size_t source_size=0;
        if (fmt>=8u) {
            const std::size_t block_bytes=fmt==8u?8u:16u;
            const std::size_t blocks_x=(bw+3u)/4u;
            const std::size_t row=blocks_x*block_bytes;
            source_size=info.swizzled?((row+15u)/16u)*((blocks_y+7u)/8u)*128u:row*blocks_y;
        } else {
            const std::size_t bpp=fmt<=2u?2u:(fmt==3u||fmt==7u?4u:(fmt==4u?0u:(fmt==5u?1u:2u)));
            const std::size_t row=fmt==4u?(bw+1u)/2u:static_cast<std::size_t>(bw)*bpp;
            source_size=info.swizzled?((row+15u)/16u)*((h+7u)/8u)*128u:row*h;
        }
        if (!source_size || source_size>(16u<<20) || !memory.contains(info.address,source_size)) {
            return view;
        }
        std::vector<std::uint8_t> source_fallback;
        const std::uint8_t *source=memory.raw_pointer(info.address,source_size);
        if(!source) {
            source_fallback.resize(source_size);
            memory.copy_out(info.address,std::span<std::uint8_t>(source_fallback));
            source=source_fallback.data();
        }
        const std::uint8_t clut_format=static_cast<std::uint8_t>(info.clut_format);
        const bool indexed=fmt>=4u && fmt<=7u;
        const std::size_t clut_bytes=indexed?std::min<std::size_t>(regs.clut_words*4u,sizeof(regs.clut)):0u;
        if(indexed && (clut_format>3u || clut_bytes==0u)){return view;}
        const std::array<std::uint32_t,12> meta={info.address,w,h,bw,fmt,clut_format,
            state.clut_shift,state.clut_mask,state.clut_start,
            static_cast<std::uint32_t>(info.swizzled),
            static_cast<std::uint32_t>(source_size),static_cast<std::uint32_t>(clut_bytes)};
        const auto *palette=reinterpret_cast<const std::uint8_t*>(regs.clut.data());
        // An exact bounded snapshot avoids the scalar 64-bit hash loop for
        // unchanged textures. Comparing all bytes preserves guest writes
        // and palette invalidation; large textures keep the previous path.
        for(auto &entry:entries_) {
            if(entry.valid && entry.snapshot &&
#ifdef PSP_GE_V20
               ge_v20::same_texture_meta(entry.meta,meta) &&
#else
               entry.meta==meta &&
#endif
               std::memcmp(entry.snapshot.get(),source,source_size)==0 &&
               (!clut_bytes || std::memcmp(entry.snapshot.get()+source_size,palette,clut_bytes)==0)) {
                entry.stamp=++clock_;
                return {entry.rgba->data(),entry.rgba->size(),entry.width,entry.height,entry.hash,true,true,entry.rgba};
            }
        }
        std::uint64_t key=1469598103934665603ull;
#ifdef PSP_TEXTURE_V9
        const bool fast_key=source_size+clut_bytes<=
#ifdef PSP_GE_V20
            ge_v20::max_snapshot;
#else
            128u*1024u;
#endif
        if(fast_key) key=(1ull<<63)|++texture_serial_;
        else {
#endif
        auto hash_bytes=[&](const std::uint8_t *p,std::size_t n) {
            for(std::size_t i=0;i<n;++i){key^=p[i];key*=1099511628211ull;}
        };
        hash_bytes(source,source_size);
        if(clut_bytes) hash_bytes(palette,clut_bytes);
        hash_bytes(reinterpret_cast<const std::uint8_t*>(meta.data()),meta.size()*sizeof(meta[0]));
#ifdef PSP_TEXTURE_V9
        key &= ~(1ull<<63);
        }
        if(!fast_key)
#endif
        for(auto &entry:entries_) {
            if(entry.valid && entry.hash==key && entry.width==w && entry.height==h) {
                entry.stamp=++clock_;
                return {entry.rgba->data(),entry.rgba->size(),entry.width,entry.height,key,true,true,entry.rgba};
            }
        }
        std::vector<std::uint8_t> clut;
        if(clut_bytes) {
            clut.resize(clut_bytes);
            for(std::size_t i=0;i<clut_bytes/4u;++i) {
                const auto word=regs.clut[i];
                clut[i*4u+0u]=static_cast<std::uint8_t>(word);
                clut[i*4u+1u]=static_cast<std::uint8_t>(word>>8u);
                clut[i*4u+2u]=static_cast<std::uint8_t>(word>>16u);
                clut[i*4u+3u]=static_cast<std::uint8_t>(word>>24u);
            }
        }
        const std::size_t needed=static_cast<std::size_t>(w)*h*4u;
        if(needed>budget_)return view;
        auto evict=[&](Entry &entry) {
            bytes_-=entry.rgba->size();
            entry.rgba.reset();
#ifdef PSP_GE_V20
            snapshot_bytes_-=entry.snapshot_size;
            entry.snapshot_size=0;
#endif
            entry.snapshot.reset();
            entry.valid=false;
        };
        auto oldest=[&]() -> Entry* {
            Entry *victim=nullptr;
            for(auto &entry:entries_)
                if(entry.valid && (!victim || entry.stamp<victim->stamp))victim=&entry;
            return victim;
        };
        while(bytes_+needed>budget_)evict(*oldest());
        Entry *slot=nullptr;
        for(auto &entry:entries_)if(!entry.valid){slot=&entry;break;}
        if(!slot){slot=oldest();evict(*slot);}
        auto decoded=std::make_shared<std::vector<std::uint8_t>>(needed);
        const std::uint32_t clut_entries=clut.empty()?0u:
            static_cast<std::uint32_t>(clut.size()/(clut_format<=2u?2u:4u));
        const auto result=poe_ge_texture_decode_ex(source,source_size,w,h,bw,fmt,
            info.swizzled?1:0,clut.empty()?nullptr:clut.data(),clut.size(),clut_format,
            clut_entries,state.clut_shift,state.clut_mask,state.clut_start,
            decoded->data(),decoded->size());
        if(result!=POE_GE_TEX_OK)return view;
        slot->rgba=std::move(decoded);
        slot->meta=meta;
        // At most 128 KiB per entry (1 MiB total), and allocation failure
        // simply leaves the original hash route active.
#ifdef PSP_GE_V20
        const auto snapshot_size=source_size+clut_bytes;
        // Metadata and bytes, not address/short hashes, authorize reuse.
        // Retire oldest snapshots without evicting reusable RGBA unnecessarily.
        if(snapshot_size<=ge_v20::max_snapshot) {
            while(snapshot_bytes_+snapshot_size>ge_v20::snapshot_budget) {
                Entry *victim=nullptr;
                for(auto &entry:entries_) if(entry.snapshot && (!victim || entry.stamp<victim->stamp)) victim=&entry;
                if(!victim) break;
                snapshot_bytes_-=victim->snapshot_size;
                victim->snapshot_size=0;
                victim->snapshot.reset();
                // A serial key without exact source bytes cannot match new content;
                // normal hashed entries still retain the original hash path.
            }
#else
        if (source_size+clut_bytes <= 128u*1024u) {
#endif
            slot->snapshot.reset(new(std::nothrow) std::uint8_t[source_size+clut_bytes]);
            if (slot->snapshot) {
#ifdef PSP_GE_V20
                slot->snapshot_size=snapshot_size;
                snapshot_bytes_+=snapshot_size;
#endif
                std::memcpy(slot->snapshot.get(),source,source_size);
                if(clut_bytes) std::memcpy(slot->snapshot.get()+source_size,palette,clut_bytes);
            }
        }
        slot->hash=key;slot->width=static_cast<std::uint16_t>(w);
        slot->height=static_cast<std::uint16_t>(h);slot->stamp=++clock_;slot->valid=true;
        bytes_+=needed;
        return {slot->rgba->data(),slot->rgba->size(),slot->width,slot->height,key,true,false,slot->rgba};
    }
private:
    struct Entry {
        std::shared_ptr<const std::vector<std::uint8_t>> rgba;
        std::unique_ptr<std::uint8_t[]> snapshot;
#ifdef PSP_GE_V20
        std::size_t snapshot_size{};
#endif
        std::array<std::uint32_t,12> meta{};
        std::uint64_t hash{},stamp{};
        std::uint16_t width{},height{};
        bool valid{};
    };
#ifdef PSP_GRAPHICS_LOW_MEMORY
    static constexpr std::size_t budget_=2u<<20;
#ifdef PSP_GE_V20
    std::array<Entry,16> entries_{};
#else
    std::array<Entry,4> entries_{};
#endif
#else
    static constexpr std::size_t budget_=4u<<20;
    std::array<Entry,8> entries_{};
#endif
    std::size_t bytes_{};
#ifdef PSP_GE_V20
    std::size_t snapshot_bytes_{};
#endif
    std::uint64_t clock_{};
#ifdef PSP_TEXTURE_V9
    std::uint64_t texture_serial_{};
#endif
};

class PspGeHleRenderer final : public p3p3ds::ge::GeRenderer {
public:
    PspGeHleRenderer(PoeGePipelineTriangleFn sink, void *sink_user,
                     PspGeHleStateCallback state_cb, void *state_user, bool (*native_ready)(void *),
                     bool (*native_preflight)(void *, const p3p3ds::ge::GeRegisters &))
        : sink_(sink), sink_user_(sink_user), state_callback_(state_cb),
          state_user_(state_user), native_ready_(native_ready), native_preflight_(native_preflight) {}
    void draw(psprecomp::GuestMemory &memory, const p3p3ds::ge::GeRegisters &regs,
              p3p3ds::ge::Prim prim, std::uint32_t count,
              std::uint32_t vertex_address, std::uint32_t index_address) override {
#ifdef PSP_V24_AUDIT
        psprecomp::GuestMemory::V24Scope audit_scope(memory,1);
#endif
        // Keep PSP-visible EDRAM correct for render-to-texture/readback while
        // forwarding the same decoded scene to the 3DS PICA200 sink.
#ifdef PSP_GPU_FIRST_V5
#ifdef PSP_GE_V22
        // The reference alpha test rejects every possible fragment. No
        // color/depth/stencil write can occur; avoid BOTH raster and native work.
        if (ge_draw_has_no_effect(regs.reg[0xD3],regs.reg[0x24],regs.reg[0x22],regs.reg[0xDB])) {
            ++v5_stats.rejected_draws;
            return;
        }
#endif
        {
            GeTimer timer{v5_stats.shadow_us};
            software_.draw_with_vertices(memory,regs,prim,count,vertex_address,index_address,vertices_);
        }
        if (ge_draw_has_no_effect(regs.reg[0xD3],regs.reg[0x24],regs.reg[0x22],regs.reg[0xDB])) {
            ++v5_stats.rejected_draws;
            return;
        }
        if (!sink_) return;
        if (native_ready_ && !native_ready_(state_user_)) { ++v5_stats.native_skipped; return; }
        ++v5_stats.shared_draws;
        v5_stats.shared_vertices+=vertices_.size();
        GeTimer native_timer{v5_stats.native_us};
#else
        software_.draw(memory, regs, prim, count, vertex_address, index_address);
        if (!sink_) return;
        if (native_ready_ && !native_ready_(state_user_)) { ++v5_stats.native_skipped; return; }
#endif
#ifdef PSP_GE_V14
        if(count==0u) return;
#ifdef PSP_GPU_FIRST_V5
        if(vertices_.empty()) return;
#endif
#endif
        if(native_preflight_ && !native_preflight_(state_user_,regs)) { ++v5_stats.native_skipped; return; }
        PoeGeState state{};
        decode_psp_ge_hle_state(regs, state);
        PspGeHleTextureView texture{};
        if (state_callback_) {
            texture=texture_cache_.update(memory,regs,state);
            state_callback_(state_user_,memory,regs,state,texture);
            if (native_ready_ && !native_ready_(state_user_)) { ++v5_stats.native_skipped; return; }
#ifdef PSP_GRAPHICS_LOW_MEMORY
            if (texture.native_unavailable) return;
#endif
        }
        if (count==0u) return;
#ifndef PSP_GPU_FIRST_V5
        p3p3ds::ge::decode_screen_vertices(memory, regs, count, vertex_address,
                                            index_address, vertices_);
#endif
        auto emit_triangle = [&](const PoeGePipelineVertex &a,const PoeGePipelineVertex &b,
                                  const PoeGePipelineVertex &c) {
            sink_(sink_user_,&a,&b,&c);
        };
        auto emit_quad = [&](const PoeGePipelineVertex &a,const PoeGePipelineVertex &b,
                             const PoeGePipelineVertex &c,const PoeGePipelineVertex &d) {
            emit_triangle(a,b,c);
            emit_triangle(c,b,d);
        };
#ifdef PSP_GE_V14
        // A bounded rolling cache covers adjacent strip triangles and the fan hub.
        // Reset per draw: no cross-draw state or guest-memory reuse.
        std::array<std::uint32_t,4> converted_ids{UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX};
        std::array<PoeGePipelineVertex,4> converted{};
        auto native_vertex=[&](std::uint32_t index) {
            const auto slot=index==0?0u:1u+index%3u;
            if(converted_ids[slot]!=index) {
                converted[slot]=convert(vertices_[index],state);
                converted_ids[slot]=index;
            }
            return converted[slot];
        };
#endif
        auto emit = [&](std::uint32_t ia,std::uint32_t ib,std::uint32_t ic) {
            if (ia>=vertices_.size() || ib>=vertices_.size() || ic>=vertices_.size()) return;
            const auto &a=vertices_[ia]; const auto &b=vertices_[ib]; const auto &c=vertices_[ic];
            if (a.clipped || b.clipped || c.clipped) return;
#ifdef PSP_GE_V14
            emit_triangle(native_vertex(ia),native_vertex(ib),native_vertex(ic));
#else
            emit_triangle(convert(a,state),convert(b,state),convert(c,state));
#endif
        };
        auto offset = [](PoeGePipelineVertex &v,float dx,float dy) {
            v.transformed.screen[0]+=dx; v.transformed.screen[1]+=dy;
            v.transformed.ndc[0]+=dx/240.0f; v.transformed.ndc[1]-=dy/136.0f;
        };
        auto emit_point = [&](PoeGePipelineVertex p) {
            auto a=p,b=p,c=p,d=p;
            offset(a,-0.5f,-0.5f); offset(b,0.5f,-0.5f);
            offset(c,-0.5f,0.5f); offset(d,0.5f,0.5f);
            emit_quad(a,b,c,d);
        };
        auto emit_line = [&](PoeGePipelineVertex a,PoeGePipelineVertex b) {
            const float dx=b.transformed.screen[0]-a.transformed.screen[0];
            const float dy=b.transformed.screen[1]-a.transformed.screen[1];
            const float length=std::sqrt(dx*dx+dy*dy);
            if (length<0.0001f) { emit_point(a); return; }
            const float nx=-dy/(2.0f*length),ny=dx/(2.0f*length);
            auto a0=a,a1=a,b0=b,b1=b;
            offset(a0,nx,ny); offset(a1,-nx,-ny);
            offset(b0,nx,ny); offset(b1,-nx,-ny);
            emit_quad(a0,b0,a1,b1);
        };
        switch (prim) {
        case p3p3ds::ge::Prim::Triangles:
            for (std::uint32_t i=0;i+2u<count;i+=3u) emit(i,i+1u,i+2u);
            break;
        case p3p3ds::ge::Prim::TriangleStrip:
            for (std::uint32_t i=2;i<count;++i)
                if (i&1u) emit(i-1u,i-2u,i); else emit(i-2u,i-1u,i);
            break;
        case p3p3ds::ge::Prim::TriangleFan:
            for (std::uint32_t i=2;i<count;++i) emit(0,i-1u,i);
            break;
        case p3p3ds::ge::Prim::Sprites:
            for (std::uint32_t i=0;i+1u<count;i+=2u) {
                const auto &a=vertices_[i],&b=vertices_[i+1u];
                if (a.clipped || b.clipped) continue;
                auto tl=convert(a,state),br=convert(b,state),tr=br,bl=tl;
                tr.transformed.screen[0]=b.x; tr.transformed.screen[1]=a.y;
                tr.transformed.ndc[0]=b.x/240.0f-1.0f; tr.transformed.ndc[1]=1.0f-a.y/136.0f;
                tr.texcoord.u=b.u; tr.texcoord.v=a.v;
                bl.transformed.screen[0]=a.x; bl.transformed.screen[1]=b.y;
                bl.transformed.ndc[0]=a.x/240.0f-1.0f; bl.transformed.ndc[1]=1.0f-b.y/136.0f;
                bl.texcoord.u=a.u; bl.texcoord.v=b.v;
                tl.color=tr.color=bl.color=br.color;
                emit_quad(tl,tr,bl,br);
            }
            break;
        case p3p3ds::ge::Prim::Points:
            for (const auto &v:vertices_) if (!v.clipped) emit_point(convert(v,state));
            break;
        case p3p3ds::ge::Prim::Lines:
            for (std::uint32_t i=0;i+1u<count;i+=2u)
                if (!vertices_[i].clipped && !vertices_[i+1u].clipped)
                    emit_line(convert(vertices_[i],state),convert(vertices_[i+1u],state));
            break;
        case p3p3ds::ge::Prim::LineStrip:
            for (std::uint32_t i=0;i+1u<count;++i)
                if (!vertices_[i].clipped && !vertices_[i+1u].clipped)
                    emit_line(convert(vertices_[i],state),convert(vertices_[i+1u],state));
            break;
        default: break;
        }
    }
    void transfer(psprecomp::GuestMemory &memory,
                  const p3p3ds::ge::GeRegisters &regs) override {
#ifdef PSP_V24_AUDIT
        psprecomp::GuestMemory::V24Scope audit_scope(memory,1);
#endif
        software_.transfer(memory, regs);
    }
    void sync() override { software_.sync(); }
    void drain() override { software_.drain(); }
    const p3p3ds::ge::DrawStats &stats() const override { return software_.stats(); }
private:
    static PoeGePipelineVertex convert(const p3p3ds::ge::ScreenVertex &v,const PoeGeState &state) {
        PoeGePipelineVertex out{};
        out.transformed.screen[0]=v.x; out.transformed.screen[1]=v.y; out.transformed.screen[2]=v.z;
        out.transformed.ndc[0]=v.x/240.0f-1.0f;
        out.transformed.ndc[1]=1.0f-v.y/136.0f;
        /* Preserve the GE post-viewport Z in 0..65535. The PICA projection
         * maps it to [-1,0] in the same direction as P3P3DS' reference GPU
         * renderer (screen_projection: z=-1/65535). */
        out.transformed.ndc[2]=v.z;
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
    bool (*native_ready_)(void *){};
    bool (*native_preflight_)(void *, const p3p3ds::ge::GeRegisters &){};
    std::vector<p3p3ds::ge::ScreenVertex> vertices_;
    PspGeHleTextureCache texture_cache_;
};
}
GeV5Stats ge_v5_stats() { return v5_stats; }
void decode_psp_ge_hle_state(const p3p3ds::ge::GeRegisters &g, PoeGeState &s) {
    poe_ge_state_reset(&s);
    auto copy43=[](PoeGumMatrix &dst,const std::array<float,12> &src) {
        for (unsigned col=0;col<4;++col) {
            for (unsigned row=0;row<3;++row) dst.m[col*4u+row]=src[col*3u+row];
            dst.m[col*4u+3u]=(col==3u)?1.0f:0.0f;
        }
    };
    copy43(s.matrices.world,g.world);
    copy43(s.matrices.view,g.view);
    copy43(s.matrices.texgen,g.tgen);
    std::copy(g.proj.begin(),g.proj.end(),s.matrices.proj.m);
    for (unsigned b=0;b<8;++b) {
        std::array<float,12> m{};
        std::copy_n(g.bone.begin()+b*12u,12u,m.begin());
        copy43(s.matrices.bones[b],m);
    }
    s.matrices.dirty=POE_GE_DIRTY_WORLD|POE_GE_DIRTY_VIEW|POE_GE_DIRTY_PROJ|
                     POE_GE_DIRTY_TGEN|POE_GE_DIRTY_BONES;
    s.primitive_type=(g.reg[0x04]>>16u)&7u;
    s.primitive_count=g.reg[0x04]&0xFFFFu;
    s.has_primitive=1;
    s.vertex_type=g.reg[0x12]&0xFFFFFFu;
    s.has_vertex_type=1;
    s.vertex_layout_valid=poe_ge_vertex_layout(s.vertex_type,&s.vertex_layout)==POE_GE_VERTEX_OK;
    s.viewport.scale_x=p3p3ds::ge::ge_float(g.reg[0x42]);
    s.viewport.scale_y=p3p3ds::ge::ge_float(g.reg[0x43]);
    s.viewport.scale_z=p3p3ds::ge::ge_float(g.reg[0x44]);
    s.viewport.offset_x=p3p3ds::ge::ge_float(g.reg[0x45]);
    s.viewport.offset_y=p3p3ds::ge::ge_float(g.reg[0x46]);
    s.viewport.offset_z=p3p3ds::ge::ge_float(g.reg[0x47]);
    s.viewport_valid_mask=0x3Fu; s.viewport_valid=1;
    s.scissor_x1=static_cast<std::uint16_t>(g.reg[0xD4]&0x3FFu);
    s.scissor_y1=static_cast<std::uint16_t>((g.reg[0xD4]>>10u)&0x3FFu);
    s.scissor_x2=static_cast<std::uint16_t>(g.reg[0xD5]&0x3FFu);
    s.scissor_y2=static_cast<std::uint16_t>((g.reg[0xD5]>>10u)&0x3FFu);
    s.scissor_valid_mask=0x0Fu; s.scissor_valid=1;
    s.near_z=static_cast<std::uint16_t>(g.reg[0xD6]&0xFFFFu);
    s.far_z=static_cast<std::uint16_t>(g.reg[0xD7]&0xFFFFu);
    s.depth_range_valid_mask=3u; s.depth_range_valid=1;
    s.clear_mode=static_cast<std::uint8_t>(g.reg[0xD3]&1u);
    s.clear_mask=static_cast<std::uint8_t>((g.reg[0xD3]>>8u)&7u);
    s.depth_test_enabled=static_cast<std::uint8_t>(g.reg[0x23]&1u);
    s.depth_function=static_cast<std::uint8_t>(g.reg[0xDE]&7u);
    s.depth_write_disabled=static_cast<std::uint8_t>(g.reg[0xE7]&1u);
    s.alpha_test_enabled=static_cast<std::uint8_t>(g.reg[0x22]&1u);
    s.alpha_test_function=static_cast<std::uint8_t>(g.reg[0xDB]&7u);
    s.alpha_test_reference=static_cast<std::uint8_t>((g.reg[0xDB]>>8u)&0xFFu);
    s.alpha_test_mask=static_cast<std::uint8_t>((g.reg[0xDB]>>16u)&0xFFu);
    s.alpha_blend_enabled=static_cast<std::uint8_t>(g.reg[0x21]&1u);
    // GE BLEND: source[3:0], destination[7:4], equation[10:8].
    s.blend_source_factor=static_cast<std::uint8_t>(g.reg[0xDF]&0xFu);
    s.blend_destination_factor=static_cast<std::uint8_t>((g.reg[0xDF]>>4u)&0xFu);
    s.blend_equation=static_cast<std::uint8_t>((g.reg[0xDF]>>8u)&7u);
    for (unsigned i=0;i<8;++i) {
        s.texture_base[i]=(g.reg[0xA0u+i]&0xFFFFF0u)|(((g.reg[0xA8u+i]>>16u)&0xFFu)<<24u);
        s.texture_buffer_width[i]=g.reg[0xA8u+i]&0xFFFFu;
        s.texture_size[i]=g.reg[0xB8u+i]&0xFFFFFFu;
        s.morph_weights[i]=p3p3ds::ge::ge_float(g.reg[0x2Cu+i]);
    }
    s.texture_base_valid=0xFFu; s.texture_width_valid=0xFFu; s.texture_size_valid=0xFFu;
    bool any_morph_weight=false;
    for (float weight:s.morph_weights) if (weight!=0.0f) any_morph_weight=true;
    if (!any_morph_weight) s.morph_weights[0]=1.0f;
    s.morph_weight_valid_mask=0xFFu;
    s.clut_base=(g.reg[0xB0]&0xFFFFF0u)|((g.reg[0xB1]&0x000F0000u)<<8u);
    s.clut_buffer_width=g.reg[0xB1]&0xFFFFFFu;
    s.clut_load=g.reg[0xC4]&0xFFFFFFu; s.clut_format=g.reg[0xC5]&0xFFFFFFu;
    s.clut_shift=static_cast<std::uint8_t>((s.clut_format>>2u)&31u);
    s.clut_csm=static_cast<std::uint8_t>((s.clut_format>>7u)&1u);
    s.clut_mask=static_cast<std::uint8_t>((s.clut_format>>8u)&0xFFu);
    if (s.clut_format==0u) s.clut_mask=0xFFu;
    s.clut_start=static_cast<std::uint8_t>((s.clut_format>>16u)&31u);
    s.texture_map_mode=g.reg[0xC0]&0xFFFFFFu;
    s.texture_pixel_format=g.reg[0xC3]&0xFFFFFFu;
    s.texture_filter=g.reg[0xC6]&0xFFFFFFu;
    s.texture_wrap=g.reg[0xC7]&0xFFFFFFu;
    s.texture_env_color=g.reg[0xCA]&0xFFFFFFu;
    s.texture_function=g.reg[0xC9]&0xFFFFFFu;
    s.has_clut_base=s.has_clut_buffer_width=s.has_clut_load=s.has_clut_format=1;
    s.has_texture_map_mode=s.has_texture_pixel_format=s.has_texture_filter=1;
    s.has_texture_wrap=s.has_texture_function=s.has_texture_env_color=1;
}

void install_psp_ge_hle_renderer(p3p3ds::KernelState &kernel,
    PoeGePipelineTriangleFn sink, void *sink_user,
    PspGeHleStateCallback state_callback, void *state_user,
    p3p3ds::ge::WorkerHooks worker_hooks, bool (*native_ready)(void *),
    bool (*native_preflight)(void *, const p3p3ds::ge::GeRegisters &)) {
    v5_stats={};
    // A null native triangle sink intentionally selects the bounded
    // software GE path. It still renders every original draw into EDRAM.
    if (!sink) hle_checkpoint("hle-ge-software-scanout", "Using guest VRAM software GE output without duplicate native geometry.");
    hle_checkpoint("hle-ge-renderer-cpu-constructing", "Constructing PSP GE CPU renderer.");
    auto cpu_renderer=std::make_unique<PspGeHleRenderer>(
        sink, sink_user, state_callback, state_user, native_ready, native_preflight);
    hle_checkpoint("hle-ge-renderer-cpu-constructed", "PSP GE CPU renderer constructed.");
    // The worker only executes the CPU GE backend. Ben10's sink now records
    // immutable draw batches; all Citro3D calls happen on the main thread.
    hle_checkpoint("hle-ge-renderer-async-constructing", "Constructing asynchronous GE renderer and worker.");
    auto async_renderer=std::make_unique<p3p3ds::ge::AsyncRenderer>(
        std::move(cpu_renderer),2u<<20u,std::move(worker_hooks),false);
    hle_checkpoint("hle-ge-renderer-async-constructed", "Asynchronous GE renderer constructed.");
    hle_checkpoint("hle-ge-renderer-set-starting", "Installing asynchronous renderer into KernelState GE.");
    kernel.ge().set_renderer(std::move(async_renderer));
    hle_checkpoint("hle-ge-renderer-set-complete", "Asynchronous renderer installed into KernelState GE.");
}
}
