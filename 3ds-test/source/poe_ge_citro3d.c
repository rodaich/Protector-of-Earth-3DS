#include "poe_ge_citro3d.h"
#include "poe_ge_shbin.h"
#include <string.h>
#include <stdlib.h>

/* Diagnostic switches are declared in poe_ge_citro3d.h. */
#if POE_GE_PROFILE
#define PROF_START() const uint64_t prof_t0_ = svcGetSystemTick()
#define PROF_ADD(field) ((field) += svcGetSystemTick() - prof_t0_)
#else
#define PROF_START() (void)0
#define PROF_ADD(field) (void)0
#endif

void poe_ge_c3d_ndc_to_target(int mode,float x,float y,float *ox,float *oy) {
    const float a = (mode & 1) ? y : x, b = (mode & 1) ? x : y;
    if (ox) *ox = (mode & 2) ? -a : a;
    if (oy) *oy = (mode & 4) ? -b : b;
}
/* Keep PSP depth strictly inside PICA's reverse-Z clip interval (-1,0). */
float poe_ge_c3d_depth_to_clip(float d) {
    const float eps = 1.0f / 4096.0f;
    float z = d / 65535.0f;
    if (!(z > 0.0f)) z = 0.0f; else if (z > 1.0f) z = 1.0f;
    return -(eps + z * (1.0f - 2.0f * eps));
}
void poe_ge_c3d_set_tilt_mode(PoeGeC3DRenderer *r,int mode) { if (r) r->tilt_mode = mode & 7; }

static void update_float_range(float *lo,float *hi,float value) {
    if (value < *lo) *lo = value;
    if (value > *hi) *hi = value;
}
static void record_ge_vertex(PoeGeC3DRenderer *r,const PoeGePipelineVertex *v) {
    const float ndc[3]={v->transformed.ndc[0],v->transformed.ndc[1],v->transformed.ndc[2]};
    const float screen[3]={v->transformed.screen[0],v->transformed.screen[1],v->transformed.screen[2]};
    const float uv[2]={v->texcoord.u,v->texcoord.v};
    const uint8_t color[4]={v->color.r,v->color.g,v->color.b,v->color.a};
    unsigned i;
    if (!r->ge_range_valid) {
        for(i=0;i<3;i++){r->ge_ndc_min[i]=r->ge_ndc_max[i]=ndc[i];r->ge_screen_min[i]=r->ge_screen_max[i]=screen[i];}
        for(i=0;i<2;i++)r->ge_uv_min[i]=r->ge_uv_max[i]=uv[i];
        for(i=0;i<4;i++)r->ge_color_min[i]=r->ge_color_max[i]=color[i];
        r->ge_range_valid=1;
    } else {
        for(i=0;i<3;i++){update_float_range(&r->ge_ndc_min[i],&r->ge_ndc_max[i],ndc[i]);update_float_range(&r->ge_screen_min[i],&r->ge_screen_max[i],screen[i]);}
        for(i=0;i<2;i++)update_float_range(&r->ge_uv_min[i],&r->ge_uv_max[i],uv[i]);
        for(i=0;i<4;i++){if(color[i]<r->ge_color_min[i])r->ge_color_min[i]=color[i];if(color[i]>r->ge_color_max[i])r->ge_color_max[i]=color[i];}
    }
    r->ge_vertices_converted++;
}
static void convert_vertex(PoeGeC3DRenderer *r, PoeGeC3DVertex *o,
                           const PoeGePipelineVertex *v) {
    record_ge_vertex(r,v);
    /* PSP GE rasterization uses its explicit viewport registers (screen
     * coordinates), not projection NDC directly. Rebase the resulting
     * 480x272 PSP viewport into the 400x240 PICA render target. */
    poe_ge_c3d_ndc_to_target(r->tilt_mode,
        (v->transformed.screen[0] / 240.0f) - 1.0f,
        1.0f - (v->transformed.screen[1] / 136.0f), &o->x, &o->y);
    /* PICA200 uses reverse-Z clip coordinates in [-w, 0]. */
    /* PSP GE depth is the post-viewport value, not clip-space NDC z.
     * Transform already calculated screen[2] = offset_z + scale_z * ndc_z.
     * Map that 0..65535 depth into PICA200's reverse-Z [-1,0] range.
     * Using ndc[2] here collapses nearly every depth to zero and can make
     * depth-tested PSP geometry disappear against a cleared depth buffer. */
    if (r->has_depth_mapping) o->z = poe_ge_c3d_depth_to_clip(v->transformed.screen[2]);
    else o->z = poe_ge_c3d_depth_to_clip((v->transformed.ndc[2] + 1.0f) * 0.5f * 65535.0f);
#if POE_GE_DIAGNOSTIC_SOLID_MAGENTA
    /* With depth disabled, keep diagnostic geometry away from the PICA clip
     * boundary when the PSP through-mode path supplies a zero Z value. */
    if (o->z == 0.0f) o->z = -0.5f;
#endif
    if (o->z > 0.0f) o->z = 0.0f;
    else if (o->z < -1.0f) o->z = -1.0f;
#if POE_GE_DIAGNOSTIC_SOLID_MAGENTA
    o->r = 1.0f; o->g = 0.0f; o->b = 1.0f; o->a = 1.0f;
#else
    o->r = (float)v->color.r / 255.0f;
    o->g = (float)v->color.g / 255.0f;
    o->b = (float)v->color.b / 255.0f;
    o->a = (float)v->color.a / 255.0f;
#endif
    o->u = v->texcoord.u;
    o->v = v->texcoord.v;
    if (r->has_texgen) {
        float u = o->u, vv = o->v;
        o->u = r->texgen.m[0] * u + r->texgen.m[4] * vv + r->texgen.m[12];
        o->v = r->texgen.m[1] * u + r->texgen.m[5] * vv + r->texgen.m[13];
    }
    o->u *= r->texture_scale_u>0.0f?r->texture_scale_u:1.0f;
    o->v *= r->texture_scale_v>0.0f?r->texture_scale_v:1.0f;
}

int poe_ge_c3d_init(PoeGeC3DRenderer *r, size_t max_vertices) {
    C3D_AttrInfo *attrs;
    if (!r || max_vertices < 3u || max_vertices > 1048576u) return 0;
    memset(r, 0, sizeof(*r));
    r->vbo = linearAlloc(max_vertices * sizeof(PoeGeC3DVertex));
    if (!r->vbo) return 0;
    r->dvlb = DVLB_ParseFile((u32 *)poe_ge_shbin, poe_ge_shbin_size);
    if (!r->dvlb) {
        linearFree(r->vbo);
        memset(r, 0, sizeof(*r));
        return 0;
    }
    if (R_FAILED(shaderProgramInit(&r->program)) ||
        R_FAILED(shaderProgramSetVsh(&r->program, &r->dvlb->DVLE[0]))) {
        shaderProgramFree(&r->program);
        DVLB_Free(r->dvlb);
        linearFree(r->vbo);
        memset(r, 0, sizeof(*r));
        return 0;
    }
    C3D_BindProgram(&r->program);
    /* PSP GE culling is not decoded into PoeGeState yet. Citro3D's default
     * face-culling mode can therefore discard every PSP sprite/quad when its
     * winding differs from PICA's front-face convention. Until PSP CULL is
     * faithfully mapped, disable PICA face culling so submitted GE geometry
     * remains visible; this is a correctness fallback, not a performance
     * optimization. */
    C3D_CullFace(GPU_CULL_NONE);
    attrs = C3D_GetAttrInfo();
    AttrInfo_Init(attrs);
    if (AttrInfo_AddLoader(attrs, 0, GPU_FLOAT, 3) < 0 ||
        AttrInfo_AddLoader(attrs, 1, GPU_FLOAT, 4) < 0 ||
        AttrInfo_AddLoader(attrs, 2, GPU_FLOAT, 2) < 0) {
        shaderProgramFree(&r->program);
        DVLB_Free(r->dvlb);
        linearFree(r->vbo);
        memset(r, 0, sizeof(*r));
        return 0;
    }
    r->capacity = max_vertices;
    r->texture_scale_u=r->texture_scale_v=1.0f;
    r->tilt_mode = POE_GE_TILT_MODE & 7;
    r->initialized = 1;
    return 1;
}

void poe_ge_c3d_set_performance_mode(PoeGeC3DRenderer *r,int enabled) {
    if(r && r->initialized) r->performance_mode=enabled?1:0;
}

void poe_ge_c3d_begin(PoeGeC3DRenderer *r) {
    if (r && r->initialized) r->count = 0;
}
int poe_ge_c3d_begin_frame(PoeGeC3DRenderer *r,C3D_RenderTarget *target) {
    if(!r||!r->initialized||!target)return 0;
    /* Draw commands are queued; the GPU reads VBO data later. Wait for the
     * previous frame before reusing this single frame-owned allocation. */
    if(!C3D_FrameBegin(C3D_FRAME_SYNCDRAW))return 0;
    for(size_t i=0;i<r->retired_count;++i)C3D_TexDelete(&r->retired_textures[i]);
    r->retired_count=0;
    r->retired_bytes=0;
    for(size_t i=0;i<POE_GE_C3D_TEXTURE_SLOTS;++i)r->texture_cache[i].used_this_frame=0;
    C3D_FrameDrawOn(target);
    poe_ge_c3d_begin(r);
    /* Reset only after SYNCDRAW has retired every queued read from the prior frame. */
    r->vbo_cursor = 0;
    r->frame_has_draws = 0;
    return 1;
}
int poe_ge_c3d_end_frame(PoeGeC3DRenderer *r) {
    if(!r||!r->initialized)return 0;
    /* Do not present an empty GE frame: the PSP guest can issue VBlank waits
     * between display-list submissions. Ending and clearing those empty
     * frames makes valid geometry appear as intermittent flashes. Keep the
     * current Citro3D frame open until at least one batch has been submitted. */
    if (r->count == 0u && !r->frame_has_draws) return 0;
    poe_ge_c3d_flush(r);
    if (!r->frame_has_draws) return 0;
    /* Publish all queued vertex slices once, immediately before submission. */
    GSPGPU_FlushDataCache(r->vbo, r->vbo_cursor * sizeof(PoeGeC3DVertex));
    /* Vertices were flushed explicitly; flush only the command list, not the 12 MiB linear heap. */
    PROF_START();
    C3D_FrameEnd(GX_CMDLIST_FLUSH);
    r->frame_has_draws = 0;
    r->prof_frames++;
    PROF_ADD(r->prof_end_frame_ticks);
    return 1;
}

void poe_ge_c3d_draw_diagnostic_triangle(PoeGeC3DRenderer *r) {
    PoeGeC3DVertex *v;
    if (!r || !r->initialized || !r->vbo) return;
    /* A known, screen-space PICA triangle isolates shader/VBO/presentation
     * from the PSP GE transform and clipping path. Cyan is deliberately
     * different from the magenta GE-vertex diagnostic color. */
    poe_ge_c3d_flush(r);
    C3D_BindProgram(&r->program);
    C3D_CullFace(GPU_CULL_NONE);
    C3D_SetScissor(GPU_SCISSOR_NORMAL, 0, 0, 400, 240);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_ALL);
    C3D_AlphaTest(false, GPU_ALWAYS, 0);
    C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
    poe_ge_c3d_bind_texture(r, NULL, 0, POE_GE_C3D_VERTEX);
    if (r->vbo_cursor + 3u > r->capacity) return;
    v = (PoeGeC3DVertex *)r->vbo + r->vbo_cursor;
    v[0] = (PoeGeC3DVertex){-0.72f, -0.62f, -0.5f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f};
    v[1] = (PoeGeC3DVertex){ 0.00f,  0.72f, -0.5f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f};
    v[2] = (PoeGeC3DVertex){ 0.72f, -0.62f, -0.5f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f};
    r->count = 3u;
    (void)poe_ge_c3d_flush(r);
}

void poe_ge_c3d_emit_triangle(void *user, const PoeGePipelineVertex *a,
                              const PoeGePipelineVertex *b,
                              const PoeGePipelineVertex *c) {
    PoeGeC3DRenderer *r = (PoeGeC3DRenderer *)user;
    PoeGeC3DVertex *d;
    if (!r || !r->initialized || !a || !b || !c || r->capacity < 3u) return;
    /* Flush full batches instead of silently dropping later scene geometry.
     * The caller flushes before changing texture/state, so this preserves the
     * currently-bound PICA200 state and draw ordering. */
    {
        size_t used = r->vbo_cursor + r->count;
        if (used > r->capacity || r->capacity - used < 3u) {
            (void)poe_ge_c3d_flush(r);
            used = r->vbo_cursor + r->count;
            if (used > r->capacity || r->capacity - used < 3u) {
                r->vbo_overflow_triangles++;
                return;
            }
        }
    }
    d = (PoeGeC3DVertex *)r->vbo + r->vbo_cursor;
    PROF_START();
    convert_vertex(r, &d[r->count++], a);
    convert_vertex(r, &d[r->count++], b);
    convert_vertex(r, &d[r->count++], c);
    PROF_ADD(r->prof_convert_ticks);
}

static uint32_t pica_tiled_index(uint32_t x,uint32_t y,uint32_t width) {
    const uint32_t morton=(x&1u)|((y&1u)<<1u)|((x&2u)<<1u)|
        ((y&2u)<<2u)|((x&4u)<<2u)|((y&4u)<<3u);
    return ((y>>3u)*(width>>3u)+(x>>3u))*64u+morton;
}
static uint32_t pica_rgba8(const uint8_t *p) {
    return ((uint32_t)p[0]<<24u)|((uint32_t)p[1]<<16u)|((uint32_t)p[2]<<8u)|p[3];
}
int poe_ge_c3d_upload_rgba_texture(C3D_Tex *t,const uint8_t *rgba,
                                  uint16_t w,uint16_t h,GPU_TEXCOLOR fmt) {
    uint32_t tw,th,x,y;
    if(!t||!rgba||!w||!h||(fmt!=GPU_RGBA8 && fmt!=GPU_RGBA4))return 0;
    tw=w<8u?8u:w; th=h<8u?8u:h;
    if(!C3D_TexInit(t,(u16)tw,(u16)th,fmt))return 0;
    for(y=0;y<th;++y)for(x=0;x<tw;++x) {
        const uint32_t sx=x%w,sy=y%h;
        const uint32_t dst=pica_tiled_index(x,th-1u-y,tw);
        const uint8_t *p=rgba+((size_t)sy*w+sx)*4u;
        if(fmt==GPU_RGBA4) {
            /* RGBA4 keeps alpha (unlike RGB565) at half the storage cost. */
            ((uint16_t*)t->data)[dst]=(uint16_t)(((p[0]>>4u)<<12u)|((p[1]>>4u)<<8u)|((p[2]>>4u)<<4u)|(p[3]>>4u));
        } else ((uint32_t*)t->data)[dst]=pica_rgba8(p);
    }
    C3D_TexFlush(t);
    return 1;
}
/* The current command list may still refer to an evicted texture's data.
 * Retire those allocations until the next SYNCDRAW, not merely a flush. */
static int evict_texture(PoeGeC3DRenderer *r,PoeGeC3DTextureEntry *entry) {
    if(entry->used_this_frame) {
        if(r->retired_count>=128u ||
           r->retired_bytes+entry->bytes>POE_GE_C3D_RETIRE_BUDGET)return 0;
        r->retired_textures[r->retired_count++]=entry->texture;
        r->retired_bytes+=entry->bytes;
    } else C3D_TexDelete(&entry->texture);
    if(r->texture==&entry->texture)r->texture=NULL;
    r->texture_cache_bytes-=entry->bytes;
    ++r->texture_evictions;
    memset(entry,0,sizeof(*entry));
    return 1;
}
static PoeGeC3DTextureEntry *oldest_texture(PoeGeC3DRenderer *r) {
    PoeGeC3DTextureEntry *oldest=NULL;
    for(size_t i=0;i<POE_GE_C3D_TEXTURE_SLOTS;++i) {
        PoeGeC3DTextureEntry *e=&r->texture_cache[i];
        if(!e->valid)continue;
        /* Prefer cold, already synchronized allocations under retire pressure. */
        if(e->used_this_frame && (r->retired_count>=128u ||
            r->retired_bytes+e->bytes>POE_GE_C3D_RETIRE_BUDGET))continue;
        if(!oldest||e->stamp<oldest->stamp)oldest=e;
    }
    return oldest;
}
static PoeGeC3DTextureEntry *cached_texture(PoeGeC3DRenderer *r,const uint8_t *rgba,
    uint16_t w,uint16_t h,uint64_t hash) {
    if(w>1024u||h>1024u)return NULL;
#ifdef PSP_GENERIC_ISO_LAUNCHER
    const GPU_TEXCOLOR format=GPU_RGBA4;
    const size_t bpp=2u;
#else
    const GPU_TEXCOLOR format=GPU_RGBA8;
    const size_t bpp=4u;
#endif
    const size_t bytes=(size_t)(w<8u?8u:w)*(h<8u?8u:h)*bpp;
    if(bytes>POE_GE_C3D_TEXTURE_BUDGET)return NULL;
    PoeGeC3DTextureEntry *slot=NULL;
    for(size_t i=0;i<POE_GE_C3D_TEXTURE_SLOTS;++i) {
        PoeGeC3DTextureEntry *e=&r->texture_cache[i];
        if(e->valid&&e->hash==hash&&e->width==w&&e->height==h) {
            ++r->texture_cache_hits;e->stamp=++r->texture_clock;e->used_this_frame=1;
            return e;
        }
        if(!e->valid&&!slot)slot=e;
    }
    while(r->texture_cache_bytes+bytes>POE_GE_C3D_TEXTURE_BUDGET || !slot) {
        PoeGeC3DTextureEntry *victim=oldest_texture(r);
        if(!victim||!evict_texture(r,victim))return NULL;
        if(!slot)slot=victim;
    }
    if(!poe_ge_c3d_upload_rgba_texture(&slot->texture,rgba,w,h,format))return NULL;
    slot->valid=1;slot->used_this_frame=1;slot->stamp=++r->texture_clock;
    slot->hash=hash;slot->width=w;slot->height=h;slot->bytes=bytes;
    r->texture_cache_bytes+=bytes;++r->texture_uploads;
    return slot;
}
int poe_ge_c3d_bind_psp_texture(PoeGeC3DRenderer *r,const uint8_t *rgba,
 uint16_t w,uint16_t h,uint64_t hash,const PoeGeState *s,
 uint16_t target_w,uint16_t target_h,int depth_test) {
    if(!r||!r->initialized||!s)return 0;
    /* Preserve ordering: submit prior vertices with their previous texture/state. */
    poe_ge_c3d_flush(r);
#if POE_GE_DIAGNOSTIC_SOLID_MAGENTA
    (void)rgba; (void)w; (void)h; (void)hash;
    r->texture = NULL;
    r->texture_scale_u = r->texture_scale_v = 1.0f;
    poe_ge_c3d_set_texgen(r, NULL);
    poe_ge_c3d_set_psp_state(r, s, target_w, target_h, depth_test);
    poe_ge_c3d_bind_texture(r, NULL, 0, POE_GE_C3D_VERTEX);
    return 1;
#endif
    /* A clear primitive never samples the previous texture. */
    if(s->clear_mode){rgba=NULL;w=h=0;}
    int success=1;
    PoeGeC3DTextureEntry *entry=NULL;
    if(rgba&&w&&h) {
        entry=cached_texture(r,rgba,w,h,hash);
        if(!entry){++r->texture_failures;success=0;}
    }
    if(entry) {
        r->texture=&entry->texture;
        r->texture_scale_u=1.0f/(float)(w<8u?8u:w);
        r->texture_scale_v=1.0f/(float)(h<8u?8u:h);
        C3D_TexSetFilter(r->texture,
            (!r->performance_mode && (s->texture_filter&0x100u))?GPU_LINEAR:GPU_NEAREST,
            (!r->performance_mode && (s->texture_filter&1u))?GPU_LINEAR:GPU_NEAREST);
        C3D_TexSetWrap(r->texture,(s->texture_wrap&1u)?GPU_CLAMP_TO_EDGE:GPU_REPEAT,
            (s->texture_wrap&0x100u)?GPU_CLAMP_TO_EDGE:GPU_REPEAT);
        C3D_TexBind(0,r->texture);
    } else {
        /* An untextured draw only unbinds; cached allocations remain reusable. */
        r->texture=NULL;
        r->texture_scale_u=r->texture_scale_v=1.0f;
    }
    /* Through vertices already carry texel coordinates. The GE texture
     * matrix is not active in this mode; applying it can collapse every
     * sprite onto one texel. Direct UVs also arrive scaled by the decoder. */
    const int through = s->has_vertex_type && (s->vertex_type & 0x800000u);
    const int direct_uv = s->has_texture_map_mode && (s->texture_map_mode & 3u) == 0u;
    poe_ge_c3d_set_texgen(r, (through || direct_uv) ? NULL : &s->matrices.texgen);
    poe_ge_c3d_set_psp_state(r,s,target_w,target_h,depth_test);
    if(r->texture) {
        if(!poe_ge_c3d_apply_psp_texture_function(s)) {
            /* Do not inherit a stale TEV configuration from the preceding
             * primitive when TFUNC has not yet been initialized. */
            PoeGeState defaults = {0};
            defaults.has_texture_function = 1;
            poe_ge_c3d_apply_psp_texture_function(&defaults);
        }
    } else poe_ge_c3d_bind_texture(r,NULL,0,POE_GE_C3D_VERTEX);
    return success;
}

void poe_ge_c3d_set_texgen(PoeGeC3DRenderer *r, const PoeGumMatrix *m) {
    if (!r) return;
    if (m) {
        r->texgen = *m;
        r->has_texgen = 1;
    } else {
        r->has_texgen = 0;
    }
}

void poe_ge_c3d_bind_texture(PoeGeC3DRenderer *r, C3D_Tex *t,
                            int linear, PoeGeC3DCombiner mode) {
    C3D_TexEnv *env;
    if (!r || !r->initialized) return;
    r->texture = t;
    if (t) {
        C3D_TexSetFilter(t, linear ? GPU_LINEAR : GPU_NEAREST,
                         linear ? GPU_LINEAR : GPU_NEAREST);
        C3D_TexBind(0, t);
    }
    env = C3D_GetTexEnv(0);
    C3D_TexEnvInit(env);
    if (!t || mode == POE_GE_C3D_VERTEX) {
        C3D_TexEnvSrc(env, C3D_Both, GPU_PRIMARY_COLOR, 0, 0);
        C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
    } else if (mode == POE_GE_C3D_TEXTURE) {
        C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, 0, 0);
        C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);
    } else {
        C3D_TexEnvSrc(env, C3D_Both, GPU_TEXTURE0, GPU_PRIMARY_COLOR, 0);
        C3D_TexEnvFunc(env, C3D_Both,
                       mode == POE_GE_C3D_ADD ? GPU_ADD : GPU_MODULATE);
    }
}

static void poe_ge_c3d_set_diagnostic_tev(void) {
    C3D_TexEnv *env0 = C3D_GetTexEnv(0);
    C3D_TexEnvInit(env0);
    C3D_TexEnvSrc(env0, C3D_Both, GPU_PRIMARY_COLOR, 0, 0);
    C3D_TexEnvFunc(env0, C3D_Both, GPU_REPLACE);
    for (int stage = 1; stage < 6; ++stage) {
        C3D_TexEnvInit(C3D_GetTexEnv(stage));
    }
}

static void poe_ge_c3d_apply_diagnostic_state(uint16_t w, uint16_t h) {
    C3D_CullFace(GPU_CULL_NONE);
    /* Isolation test: remove scissor as a possible source of total clipping. */
    C3D_SetScissor(GPU_SCISSOR_DISABLE, 0, 0, w, h);
    C3D_DepthMap(true, -1.0f, 0.0f);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_ALL);
    C3D_AlphaTest(false, GPU_ALWAYS, 0);
    C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
    poe_ge_c3d_set_diagnostic_tev();
}

/* Map inclusive PSP scissor coordinates through the same axis swap/signs
 * used by vertex projection. C3D scissor edges are native framebuffer pixels. */
static void poe_ge_c3d_apply_state_tilt(const PoeGeState *s, uint16_t w, uint16_t h,
                                      int depth,int tilt) {
#if POE_GE_DIAGNOSTIC_SOLID_MAGENTA
    (void)s; (void)depth;
    poe_ge_c3d_apply_diagnostic_state(w, h);
    return;
#endif
    if (s && s->scissor_valid && w && h) {
        uint32_t sx0=s->scissor_x1, sx1=(uint32_t)s->scissor_x2+1u;
        uint32_t sy0=s->scissor_y1, sy1=(uint32_t)s->scissor_y2+1u;
        if(sx0>480u)sx0=480u;if(sx1>480u)sx1=480u;
        if(sy0>272u)sy0=272u;if(sy1>272u)sy1=272u;
        if(sx0>=sx1 || sy0>=sy1) {
            C3D_SetScissor(GPU_SCISSOR_INVERT,0,0,w,h);
        } else {
            /* PSP screen Y points down; NDC Y points up. */
            uint32_t a0=sx0,a1=sx1,ad=480u;
            uint32_t b0=272u-sy1,b1=272u-sy0,bd=272u;
            if(tilt&1) {
                uint32_t t=a0;a0=b0;b0=t;
                t=a1;a1=b1;b1=t;t=ad;ad=bd;bd=t;
            }
            if(tilt&2){uint32_t t=a0;a0=ad-a1;a1=ad-t;}
            if(tilt&4){uint32_t t=b0;b0=bd-b1;b1=bd-t;}
            C3D_SetScissor(GPU_SCISSOR_NORMAL,
                a0*w/ad,b0*h/bd,(a1*w+ad-1u)/ad,(b1*h+bd-1u)/bd);
        }
    } else {
        C3D_SetScissor(GPU_SCISSOR_NORMAL, 0, 0, w, h);
    }
    C3D_DepthMap(true, -1.0f, 0.0f);
    if (s && s->clear_mode) {
        /* GE clear primitives bypass alpha/blend/depth rejection and have
         * independent RGB, alpha and depth write enables. PSP stencil lives
         * in framebuffer alpha; this preserves that alpha channel but does
         * not emulate the separate PICA stencil plane. */
        unsigned mask=0u;
        if(s->clear_mask&1u) mask|=GPU_WRITE_RED|GPU_WRITE_GREEN|GPU_WRITE_BLUE;
        if(s->clear_mask&2u) mask|=GPU_WRITE_ALPHA;
        if(s->clear_mask&4u) mask|=GPU_WRITE_DEPTH;
        C3D_CullFace(GPU_CULL_NONE);
        C3D_DepthTest(true,GPU_ALWAYS,(GPU_WRITEMASK)mask);
        C3D_AlphaTest(false,GPU_ALWAYS,0);
        C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_ONE,GPU_ZERO,GPU_ONE,GPU_ZERO);
        poe_ge_c3d_set_diagnostic_tev();
        return;
    }
    /* PSP GE ZTEST enum and PICA TESTFUNC order match the reference
     * P3P3DS backend; do not reverse the comparison a second time. */
    C3D_DepthTest(depth != 0 && s && s->depth_test_enabled,
        s ? (GPU_TESTFUNC)(s->depth_function & 7u) : GPU_ALWAYS,
        (s && s->depth_write_disabled) ? GPU_WRITE_COLOR : GPU_WRITE_ALL);
    /* PSP ATEST compares (fragment alpha & mask) against (reference & mask).
     * PICA's native alpha test has no mask input, so map the exact full-mask
     * case and the degenerate zero-mask case; do not silently pretend partial
     * masks are equivalent to an unmasked comparison. */
    if (s && s->alpha_test_enabled) {
        const unsigned mask = s->alpha_test_mask;
        const unsigned function = s->alpha_test_function & 7u;
        if (mask == 0xFFu) {
            C3D_AlphaTest(true, (GPU_TESTFUNC)function, s->alpha_test_reference);
        } else if (mask == 0u) {
            const unsigned ref = 0u, value = 0u;
            int pass = 0;
            switch (function) {
            case 0: pass = 0; break;
            case 1: pass = 1; break;
            case 2: pass = value == ref; break;
            case 3: pass = value != ref; break;
            case 4: pass = value < ref; break;
            case 5: pass = value <= ref; break;
            case 6: pass = value > ref; break;
            case 7: pass = value >= ref; break;
            }
            C3D_AlphaTest(true, pass ? GPU_ALWAYS : GPU_NEVER, 0);
        } else {
            C3D_AlphaTest(false, GPU_ALWAYS, 0);
        }
    } else {
        C3D_AlphaTest(false, GPU_ALWAYS, 0);
    }

    /* Exact common PSP blend subset: OTHER_COLOR, inverse OTHER_COLOR,
     * SRC_ALPHA, inverse SRC_ALPHA, DST_ALPHA and inverse DST_ALPHA.
     * Double-alpha and FIX factors need shader/dual-constant emulation and
     * are deliberately not approximated as ordinary alpha factors. */
    if (s && s->alpha_blend_enabled) {
        GPU_BLENDFACTOR src = GPU_ONE, dst = GPU_ZERO;
        int supported = 1;
        switch (s->blend_source_factor) {
        case 0: src = GPU_DST_COLOR; break;
        case 1: src = GPU_ONE_MINUS_DST_COLOR; break;
        case 2: src = GPU_SRC_ALPHA; break;
        case 3: src = GPU_ONE_MINUS_SRC_ALPHA; break;
        case 4: src = GPU_DST_ALPHA; break;
        case 5: src = GPU_ONE_MINUS_DST_ALPHA; break;
        default: supported = 0; break;
        }
        switch (s->blend_destination_factor) {
        case 0: dst = GPU_SRC_COLOR; break;
        case 1: dst = GPU_ONE_MINUS_SRC_COLOR; break;
        case 2: dst = GPU_SRC_ALPHA; break;
        case 3: dst = GPU_ONE_MINUS_SRC_ALPHA; break;
        case 4: dst = GPU_DST_ALPHA; break;
        case 5: dst = GPU_ONE_MINUS_DST_ALPHA; break;
        default: supported = 0; break;
        }
        GPU_BLENDEQUATION equation = GPU_BLEND_ADD;
        switch (s->blend_equation) {
        case 0: equation = GPU_BLEND_ADD; break;
        case 1: equation = GPU_BLEND_SUBTRACT; break;
        case 2: equation = GPU_BLEND_REVERSE_SUBTRACT; break;
        case 3: equation = GPU_BLEND_MIN; break;
        case 4: equation = GPU_BLEND_MAX; break;
        default: supported = 0; break; /* PSP ABS difference has no native PICA equation. */
        }
        if (supported) C3D_AlphaBlend(equation, equation, src, dst, src, dst);
        else C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
    } else {
        C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
    }
}

void poe_ge_c3d_apply_state(const PoeGeState *s,uint16_t w,uint16_t h,int depth) {
    poe_ge_c3d_apply_state_tilt(s,w,h,depth,POE_GE_TILT_MODE&7);
}

int poe_ge_c3d_apply_psp_texture_function(const PoeGeState *s) {
    C3D_TexEnv *env; unsigned mode; int tcc;
    if (!s || !s->has_texture_function) return 0;
    mode = s->texture_function & 7u; tcc = (s->texture_function & 0x100u) != 0;
    if (mode > 4u) return 0;
    env = C3D_GetTexEnv(0); C3D_TexEnvInit(env);
    switch (mode) {
    case 0: /* MODULATE */
        C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);
        C3D_TexEnvFunc(env,C3D_RGB,GPU_MODULATE); break;
    case 1: /* DECAL: texture alpha participates only with TCC=RGBA. */
        if (tcc) {
            C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,GPU_PRIMARY_COLOR,GPU_TEXTURE0);
            C3D_TexEnvOpRgb(env,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_ALPHA);
            C3D_TexEnvFunc(env,C3D_RGB,GPU_INTERPOLATE);
        } else {
            C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,0,0);
            C3D_TexEnvFunc(env,C3D_RGB,GPU_REPLACE);
        }
        break;
    case 2: /* BLEND: env * tex.rgb + primary * (1-tex.rgb) */
        C3D_TexEnvSrc(env,C3D_RGB,GPU_CONSTANT,GPU_PRIMARY_COLOR,GPU_TEXTURE0);
        C3D_TexEnvOpRgb(env,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_COLOR,GPU_TEVOP_RGB_SRC_COLOR);
        C3D_TexEnvFunc(env,C3D_RGB,GPU_INTERPOLATE);
        C3D_TexEnvColor(env,0xFF000000u | (s->has_texture_env_color ? s->texture_env_color : 0u)); break;
    case 3: /* REPLACE */
        C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,0,0);
        C3D_TexEnvFunc(env,C3D_RGB,GPU_REPLACE); break;
    case 4: /* ADD */
        C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);
        C3D_TexEnvFunc(env,C3D_RGB,GPU_ADD); break;
    }
    if (!tcc || mode == 1u) {
        C3D_TexEnvSrc(env,C3D_Alpha,GPU_PRIMARY_COLOR,0,0);
        C3D_TexEnvFunc(env,C3D_Alpha,GPU_REPLACE);
    } else if (mode == 3u) {
        C3D_TexEnvSrc(env,C3D_Alpha,GPU_TEXTURE0,0,0);
        C3D_TexEnvFunc(env,C3D_Alpha,GPU_REPLACE);
    } else {
        C3D_TexEnvSrc(env,C3D_Alpha,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);
        C3D_TexEnvFunc(env,C3D_Alpha,GPU_MODULATE);
    }
    /* TFUNC bit 16 doubles RGB only, never the generated alpha. */
    if(s->texture_function & 0x10000u)
        C3D_TexEnvScale(env,C3D_RGB,GPU_TEVSCALE_2);
    C3D_DirtyTexEnv(env); return 1;
}

void poe_ge_c3d_set_psp_state(PoeGeC3DRenderer *r,const PoeGeState *s,uint16_t w,uint16_t h,int depth) {
    PROF_START();
    if (r && s) {
        r->has_depth_mapping = s->viewport_valid;
        if (r->has_depth_mapping) {
            r->depth_near = (float)s->near_z; r->depth_far = (float)s->far_z;
            r->viewport_offset_z = s->viewport.offset_z; r->viewport_scale_z = s->viewport.scale_z;
        }
    }
    poe_ge_c3d_apply_state_tilt(s,w,h,depth,r?r->tilt_mode:(POE_GE_TILT_MODE&7));
    if (r) PROF_ADD(r->prof_state_ticks);
}

int poe_ge_c3d_flush(PoeGeC3DRenderer *r) {
    C3D_BufInfo *buf;
    size_t submitted_vertices;
    PROF_START();
    if (!r || !r->initialized || r->count == 0) return 0;
    if (r->vbo_cursor > r->capacity || r->count > r->capacity - r->vbo_cursor || (r->count % 3u) != 0u) {
        r->pica_invalid_triangle_batches++;
        r->count = 0;
        return 0;
    }
    if (r->count > 0x7FFFFFFFu || !r->vbo) {
        r->pica_invalid_triangle_batches++;
        r->count = 0;
        return 0;
    }
#if POE_GE_DIAGNOSTIC_SYNTHETIC_TRIANGLE
    /* Deterministic pipeline proof: replace only the first submitted batch
     * of each frame. The normal GE path is restored by setting this flag to 0. */
    if (!r->frame_has_draws && r->capacity - r->vbo_cursor >= 3u) {
        PoeGeC3DVertex *v = (PoeGeC3DVertex *)r->vbo + r->vbo_cursor;
        v[0] = (PoeGeC3DVertex){-0.75f,-0.75f,-0.5f,1.0f,0.0f,1.0f,1.0f,0.0f,0.0f};
        v[1] = (PoeGeC3DVertex){ 0.75f,-0.75f,-0.5f,1.0f,0.0f,1.0f,1.0f,1.0f,0.0f};
        v[2] = (PoeGeC3DVertex){ 0.00f, 0.75f,-0.5f,1.0f,0.0f,1.0f,1.0f,0.5f,1.0f};
        r->count = 3u;
    }
#endif
#if POE_GE_DIAGNOSTIC_ORIENTATION
    /* Override the synthetic triangle with four independently coloured corner markers. */
    if (!r->frame_has_draws && r->capacity - r->vbo_cursor >= 12u) {
        static const float corner[4][2] = {{-1.0f, 1.0f},{1.0f, 1.0f},{-1.0f,-1.0f},{1.0f,-1.0f}};
        static const float rgb[4][3] = {{1,0,0},{0,1,0},{0,0,1},{1,1,0}};
        PoeGeC3DVertex *v = (PoeGeC3DVertex *)r->vbo + r->vbo_cursor;
        for (unsigned k = 0; k < 4u; ++k) {
            const float sx = -corner[k][0], sy = -corner[k][1];
            const float p[3][2] = {{corner[k][0], corner[k][1]},
                                   {corner[k][0] + sx * 0.5f, corner[k][1]},
                                   {corner[k][0], corner[k][1] + sy * 0.5f}};
            for (unsigned j = 0; j < 3u; ++j) {
                PoeGeC3DVertex *o = &v[k * 3u + j];
                o->z = -0.5f; o->r = rgb[k][0]; o->g = rgb[k][1]; o->b = rgb[k][2]; o->a = 1.0f; o->u = o->v = 0.0f;
                poe_ge_c3d_ndc_to_target(r->tilt_mode, p[j][0], p[j][1], &o->x, &o->y);
            }
        }
        r->count = 12u;
    }
#endif
    submitted_vertices = r->count;
    C3D_BindProgram(&r->program);
    C3D_CullFace(GPU_CULL_NONE);
#if POE_GE_DIAGNOSTIC_SOLID_MAGENTA
    poe_ge_c3d_set_diagnostic_tev();
    C3D_SetScissor(GPU_SCISSOR_DISABLE, 0, 0, 0, 0);
    C3D_DepthMap(true, -1.0f, 0.0f);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_ALL);
    C3D_AlphaTest(false, GPU_ALWAYS, 0);
    C3D_AlphaBlend(GPU_BLEND_ADD, GPU_BLEND_ADD, GPU_ONE, GPU_ZERO, GPU_ONE, GPU_ZERO);
#endif
    buf = C3D_GetBufInfo();
    BufInfo_Init(buf);
    /* Keep the established 9-float / 36-byte layout and 0x210 permutation. */
    BufInfo_Add(buf, (PoeGeC3DVertex *)r->vbo + r->vbo_cursor, sizeof(PoeGeC3DVertex), 3, 0x210);
    C3D_DrawArrays(GPU_TRIANGLES, 0, (int)submitted_vertices);
    r->vbo_cursor += submitted_vertices;
    r->pica_draw_calls++;
    r->pica_vertices_submitted += submitted_vertices;
    r->frame_has_draws = 1;
    r->count = 0;
    PROF_ADD(r->prof_flush_ticks);
    return 1;
}

void poe_ge_c3d_destroy(PoeGeC3DRenderer *r) {
    if (!r) return;
    for(size_t i=0;i<POE_GE_C3D_TEXTURE_SLOTS;++i)
        if(r->texture_cache[i].valid)C3D_TexDelete(&r->texture_cache[i].texture);
    for(size_t i=0;i<r->retired_count;++i) C3D_TexDelete(&r->retired_textures[i]);
    if (r->vbo) linearFree(r->vbo);
    if (r->initialized) shaderProgramFree(&r->program);
    if (r->dvlb) DVLB_Free(r->dvlb);
    memset(r, 0, sizeof(*r));
}
