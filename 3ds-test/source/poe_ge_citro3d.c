#include "poe_ge_citro3d.h"
#include "poe_ge_shbin.h"
#include <string.h>

static void convert_vertex(PoeGeC3DRenderer *r, PoeGeC3DVertex *o,
                           const PoeGePipelineVertex *v) {
    o->x = v->transformed.ndc[0];
    o->y = v->transformed.ndc[1];
    /* PICA200 uses reverse-Z clip coordinates in [-w, 0]. */
    if (r->has_depth_mapping && r->depth_far != r->depth_near) {\n        const float screen_z = r->viewport_offset_z + r->viewport_scale_z * v->transformed.ndc[2];\n        o->z = -1.0f + (screen_z - r->depth_near) / (r->depth_far - r->depth_near);\n    } else {\n        o->z = -(v->transformed.ndc[2] + 1.0f) * 0.5f;\n    }
    o->r = (float)v->color.r / 255.0f;
    o->g = (float)v->color.g / 255.0f;
    o->b = (float)v->color.b / 255.0f;
    o->a = (float)v->color.a / 255.0f;
    o->u = v->texcoord.u;
    o->v = v->texcoord.v;
    if (r->has_texgen) {
        float u = o->u, vv = o->v;
        o->u = r->texgen.m[0] * u + r->texgen.m[4] * vv + r->texgen.m[12];
        o->v = r->texgen.m[1] * u + r->texgen.m[5] * vv + r->texgen.m[13];
    }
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
    r->initialized = 1;
    return 1;
}

void poe_ge_c3d_begin(PoeGeC3DRenderer *r) {
    if (r && r->initialized) r->count = 0;
}

void poe_ge_c3d_emit_triangle(void *user, const PoeGePipelineVertex *a,
                              const PoeGePipelineVertex *b,
                              const PoeGePipelineVertex *c) {
    PoeGeC3DRenderer *r = (PoeGeC3DRenderer *)user;
    PoeGeC3DVertex *d;
    if (!r || !r->initialized || !a || !b || !c ||
        r->count > r->capacity || r->capacity - r->count < 3u) return;
    d = (PoeGeC3DVertex *)r->vbo;
    convert_vertex(r, &d[r->count++], a);
    convert_vertex(r, &d[r->count++], b);
    convert_vertex(r, &d[r->count++], c);
}

int poe_ge_c3d_upload_rgba_texture(C3D_Tex *t, const uint8_t *rgba,
                                  uint16_t w, uint16_t h, GPU_TEXCOLOR fmt) {
    if (!t || !rgba || !w || !h || !C3D_TexInit(t, w, h, fmt)) return 0;
    C3D_TexUpload(t, rgba);
    C3D_TexFlush(t);
    return 1;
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

void poe_ge_c3d_apply_state(const PoeGeState *s, uint16_t w, uint16_t h,
                            int depth) {
    if (s && s->scissor_valid && w && h) {
        uint32_t x1 = (uint32_t)s->scissor_x1 * w / 480u;
        uint32_t y1 = (uint32_t)s->scissor_y1 * h / 272u;
        uint32_t x2 = (uint32_t)(s->scissor_x2 + 1u) * w / 480u;
        uint32_t y2 = (uint32_t)(s->scissor_y2 + 1u) * h / 272u;
        if (x1 > w) x1 = w;
        if (y1 > h) y1 = h;
        if (x2 > w) x2 = w;
        if (y2 > h) y2 = h;
        if (x2 < x1) x2 = x1;
        if (y2 < y1) y2 = y1;
        C3D_SetScissor(GPU_SCISSOR_NORMAL, x1, y1, x2, y2);
    } else {
        C3D_SetScissor(GPU_SCISSOR_NORMAL, 0, 0, w, h);
    }
    C3D_DepthMap(true, -1.0f, 0.0f);
    C3D_DepthTest(depth != 0, GPU_GEQUAL, GPU_WRITE_ALL);
}

void poe_ge_c3d_set_psp_state(PoeGeC3DRenderer *r,const PoeGeState *s,uint16_t w,uint16_t h,int depth) {\n    if (r && s) {\n        r->has_depth_mapping = s->depth_range_valid && s->viewport_valid;\n        if (r->has_depth_mapping) {\n            r->depth_near = (float)s->near_z; r->depth_far = (float)s->far_z;\n            r->viewport_offset_z = s->viewport.offset_z; r->viewport_scale_z = s->viewport.scale_z;\n        }\n    }\n    poe_ge_c3d_apply_state(s,w,h,depth);\n}\n\nint poe_ge_c3d_flush(PoeGeC3DRenderer *r) {
    C3D_BufInfo *buf;
    if (!r || !r->initialized || r->count == 0) return 0;
    if (r->count > 0x7FFFFFFFu) return 0;
    C3D_BindProgram(&r->program);
    buf = C3D_GetBufInfo();
    BufInfo_Init(buf);
    BufInfo_Add(buf, r->vbo, sizeof(PoeGeC3DVertex), 3, 0x210);
    GSPGPU_FlushDataCache(r->vbo, r->count * sizeof(PoeGeC3DVertex));
    C3D_DrawArrays(GPU_TRIANGLES, 0, (int)r->count);
    return 1;
}

void poe_ge_c3d_destroy(PoeGeC3DRenderer *r) {
    if (!r) return;
    if (r->vbo) linearFree(r->vbo);
    if (r->initialized) shaderProgramFree(&r->program);
    if (r->dvlb) DVLB_Free(r->dvlb);
    memset(r, 0, sizeof(*r));
}
