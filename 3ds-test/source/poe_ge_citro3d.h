#ifndef POE_GE_CITRO3D_H
#define POE_GE_CITRO3D_H
#include <stddef.h>
#include <stdint.h>
#include <3ds.h>
#include <citro3d.h>

/* Diagnostic overrides are opt-in. The default build must render the
 * guest's real PSP geometry, vertex colors and decoded textures. */
#ifndef POE_GE_DIAGNOSTIC_SOLID_MAGENTA
#define POE_GE_DIAGNOSTIC_SOLID_MAGENTA 0
#endif
#ifndef POE_GE_DIAGNOSTIC_SYNTHETIC_TRIANGLE
#define POE_GE_DIAGNOSTIC_SYNTHETIC_TRIANGLE 0
#endif
#ifndef POE_GE_DIAGNOSTIC_ORIENTATION
#define POE_GE_DIAGNOSTIC_ORIENTATION 0
#endif
#ifndef POE_GE_TILT_MODE
#define POE_GE_TILT_MODE 5
#endif
#ifndef POE_GE_PROFILE
#define POE_GE_PROFILE 1
#endif
#include "poe_ge_pipeline.h"
#include "poe_ge_state.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { POE_GE_C3D_VERTEX=0, POE_GE_C3D_TEXTURE=1, POE_GE_C3D_MODULATE=2, POE_GE_C3D_ADD=3 } PoeGeC3DCombiner;
typedef struct { float x,y,z,r,g,b,a,u,v; } PoeGeC3DVertex;
#ifdef PSP_GENERIC_ISO_LAUNCHER
#define POE_GE_C3D_TEXTURE_SLOTS 4u
#define POE_GE_C3D_TEXTURE_BUDGET (2u<<20)
#define POE_GE_C3D_RETIRE_BUDGET (3u<<20)
#else
#define POE_GE_C3D_TEXTURE_SLOTS 8u
#define POE_GE_C3D_TEXTURE_BUDGET (4u<<20)
#define POE_GE_C3D_RETIRE_BUDGET (8u<<20)
#endif
typedef struct {
 C3D_Tex texture; uint64_t hash,stamp; size_t bytes;
 uint16_t width,height; int valid,used_this_frame;
} PoeGeC3DTextureEntry;
typedef struct {
 DVLB_s *dvlb; shaderProgram_s program; void *vbo; C3D_Tex retired_textures[128]; size_t retired_count;
 size_t capacity,count; C3D_Tex *texture; PoeGumMatrix texgen;
 PoeGeC3DTextureEntry texture_cache[POE_GE_C3D_TEXTURE_SLOTS];
 size_t texture_cache_bytes,retired_bytes;
 uint64_t texture_clock,texture_cache_hits,texture_uploads,texture_evictions,texture_failures;
 int has_texgen,initialized,performance_mode; float texture_scale_u,texture_scale_v;
 float depth_near,depth_far,viewport_offset_z,viewport_scale_z;
 int has_depth_mapping,frame_has_draws;
 int tilt_mode;
 uint64_t prof_convert_ticks,prof_flush_ticks,prof_state_ticks,prof_end_frame_ticks,prof_frames;
 size_t vbo_cursor;               /* vertices queued in this frame; each draw owns a slice */
 uint64_t vbo_overflow_triangles; /* triangles discarded when the frame VBO is full */
 uint64_t pica_draw_calls,pica_vertices_submitted,pica_invalid_triangle_batches;
 uint64_t ge_vertices_converted;
 float ge_ndc_min[3],ge_ndc_max[3],ge_screen_min[3],ge_screen_max[3];
 float ge_uv_min[2],ge_uv_max[2];
 uint8_t ge_color_min[4],ge_color_max[4];
 int ge_range_valid;
} PoeGeC3DRenderer;
int poe_ge_c3d_init(PoeGeC3DRenderer *renderer,size_t max_vertices);
void poe_ge_c3d_set_performance_mode(PoeGeC3DRenderer *renderer,int enabled);
void poe_ge_c3d_begin(PoeGeC3DRenderer *renderer);
int poe_ge_c3d_begin_frame(PoeGeC3DRenderer *renderer,C3D_RenderTarget *target);
int poe_ge_c3d_end_frame(PoeGeC3DRenderer *renderer);
void poe_ge_c3d_draw_diagnostic_triangle(PoeGeC3DRenderer *renderer);
void poe_ge_c3d_emit_triangle(void *user,const PoeGePipelineVertex *a,const PoeGePipelineVertex *b,const PoeGePipelineVertex *c);
int poe_ge_c3d_upload_rgba_texture(C3D_Tex *texture,const uint8_t *rgba,uint16_t width,uint16_t height,GPU_TEXCOLOR format);
int poe_ge_c3d_bind_psp_texture(PoeGeC3DRenderer *renderer,const uint8_t *rgba,
 uint16_t width,uint16_t height,uint64_t content_hash,const PoeGeState *state,
 uint16_t target_width,uint16_t target_height,int depth_test);
void poe_ge_c3d_set_texgen(PoeGeC3DRenderer *renderer,const PoeGumMatrix *matrix);
void poe_ge_c3d_bind_texture(PoeGeC3DRenderer *renderer,C3D_Tex *texture,int linear_filter,PoeGeC3DCombiner combiner);
void poe_ge_c3d_apply_state(const PoeGeState *state,uint16_t target_width,uint16_t target_height,int depth_test);
void poe_ge_c3d_set_psp_state(PoeGeC3DRenderer *renderer,const PoeGeState *state,uint16_t target_width,uint16_t target_height,int depth_test);
int poe_ge_c3d_apply_psp_texture_function(const PoeGeState *state);
void poe_ge_c3d_ndc_to_target(int mode,float x,float y,float *out_x,float *out_y);
float poe_ge_c3d_depth_to_clip(float psp_depth_0_65535);
void poe_ge_c3d_set_tilt_mode(PoeGeC3DRenderer *renderer,int mode);
int poe_ge_c3d_flush(PoeGeC3DRenderer *renderer);
void poe_ge_c3d_destroy(PoeGeC3DRenderer *renderer);
#ifdef __cplusplus
}
#endif
#endif
