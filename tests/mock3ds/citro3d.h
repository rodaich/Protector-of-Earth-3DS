#ifndef MOCK_CITRO3D_H
#define MOCK_CITRO3D_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef int Result;
#define R_FAILED(x) ((x) < 0)
typedef struct { int d; } DVLE_s; typedef struct { DVLE_s DVLE[1]; } DVLB_s;
typedef struct { int d; } shaderProgram_s;
typedef struct { void *data; } C3D_Tex;
typedef struct { int d; } C3D_BufInfo; typedef struct { int d; } C3D_AttrInfo;
typedef struct { int d; } C3D_TexEnv; typedef struct { int d; } C3D_RenderTarget;
typedef int GPU_WRITEMASK; typedef int GPU_TESTFUNC; typedef int GPU_BLENDFACTOR; typedef int GPU_BLENDEQUATION; typedef int GPU_TEXCOLOR;
enum { GPU_FLOAT, GPU_CULL_NONE, GPU_SCISSOR_NORMAL, GPU_SCISSOR_DISABLE, GPU_NEVER, GPU_ALWAYS,
 GPU_WRITE_ALL, GPU_WRITE_COLOR, GPU_BLEND_ADD, GPU_BLEND_SUBTRACT, GPU_BLEND_REVERSE_SUBTRACT, GPU_BLEND_MIN,
 GPU_BLEND_MAX, GPU_ONE, GPU_ZERO, GPU_DST_COLOR, GPU_ONE_MINUS_DST_COLOR, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA,
 GPU_DST_ALPHA, GPU_ONE_MINUS_DST_ALPHA, GPU_SRC_COLOR, GPU_ONE_MINUS_SRC_COLOR, GPU_TRIANGLES, GPU_RGBA8,
 GPU_LINEAR, GPU_NEAREST, GPU_CLAMP_TO_EDGE, GPU_REPEAT, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_CONSTANT,
 GPU_REPLACE, GPU_MODULATE, GPU_ADD, GPU_INTERPOLATE, GPU_TEVOP_RGB_SRC_COLOR, GPU_TEVOP_RGB_SRC_ALPHA,
 C3D_Both, C3D_RGB, C3D_Alpha };
#define GPU_WRITE_RED 1
#define GPU_WRITE_GREEN 2
#define GPU_WRITE_BLUE 4
#define GPU_WRITE_ALPHA 8
#define GPU_WRITE_DEPTH 16
#define C3D_FRAME_SYNCDRAW 1
#define GX_CMDLIST_FLUSH 1
typedef struct { const float *live; size_t stride; } mock_buf_t;
typedef struct { const float *live; int first, count; } mock_draw_t;
typedef struct { int n; float first_x[8]; float last_x[8]; int count[8]; } mock_gpu_result_t;
extern mock_gpu_result_t mock_result;
extern int mock_last_frame_flags;
extern int mock_last_end_flags;
void *linearAlloc(size_t); void linearFree(void *);
void mock_reset_all(void);
static inline DVLB_s *DVLB_ParseFile(u32 *p, u32 n) { (void)p; (void)n; static DVLB_s d; return &d; }
static inline void DVLB_Free(DVLB_s *d) { (void)d; }
static inline Result shaderProgramInit(shaderProgram_s *p) { (void)p; return 0; }
static inline Result shaderProgramSetVsh(shaderProgram_s *p, DVLE_s *e) { (void)p; (void)e; return 0; }
static inline Result shaderProgramFree(shaderProgram_s *p) { (void)p; return 0; }
static inline void C3D_BindProgram(shaderProgram_s *p) { (void)p; }
static inline void C3D_CullFace(int m) { (void)m; }
static inline C3D_AttrInfo *C3D_GetAttrInfo(void) { static C3D_AttrInfo a; return &a; }
static inline void AttrInfo_Init(C3D_AttrInfo *a) { (void)a; }
static inline int AttrInfo_AddLoader(C3D_AttrInfo *a, int r, int t, int n) { (void)a; (void)r; (void)t; (void)n; return 0; }
static inline void C3D_SetScissor(int m, u32 a, u32 b, u32 c, u32 d) { (void)m; (void)a; (void)b; (void)c; (void)d; }
static inline void C3D_DepthMap(int z, float s, float o) { (void)z; (void)s; (void)o; }
static inline void C3D_DepthTest(int e, int f, int w) { (void)e; (void)f; (void)w; }
static inline void C3D_AlphaTest(int e, int f, int r) { (void)e; (void)f; (void)r; }
static inline void C3D_AlphaBlend(int a, int b, int c, int d, int e, int f) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; }
static inline C3D_TexEnv *C3D_GetTexEnv(int i) { static C3D_TexEnv e[6]; return &e[i]; }
static inline void C3D_TexEnvInit(C3D_TexEnv *e) { (void)e; }
static inline void C3D_TexEnvSrc(C3D_TexEnv *e, int m, int a, int b, int c) { (void)e; (void)m; (void)a; (void)b; (void)c; }
static inline void C3D_TexEnvFunc(C3D_TexEnv *e, int m, int f) { (void)e; (void)m; (void)f; }
static inline void C3D_TexEnvOpRgb(C3D_TexEnv *e, int a, int b, int c) { (void)e; (void)a; (void)b; (void)c; }
static inline void C3D_TexEnvColor(C3D_TexEnv *e, u32 c) { (void)e; (void)c; }
static inline void C3D_DirtyTexEnv(C3D_TexEnv *e) { (void)e; }
static inline void C3D_TexSetFilter(C3D_Tex *t, int a, int b) { (void)t; (void)a; (void)b; }
static inline void C3D_TexSetWrap(C3D_Tex *t, int a, int b) { (void)t; (void)a; (void)b; }
static inline void C3D_TexBind(int i, C3D_Tex *t) { (void)i; (void)t; }
static inline int C3D_TexInit(C3D_Tex *t, u16 w, u16 h, int f) { (void)f; t->data = calloc((size_t)w * h, 4); return t->data != NULL; }
static inline void C3D_TexFlush(C3D_Tex *t) { (void)t; }
static inline void C3D_TexDelete(C3D_Tex *t) { free(t->data); t->data = NULL; }
C3D_BufInfo *C3D_GetBufInfo(void); void BufInfo_Init(C3D_BufInfo *b);
int BufInfo_Add(C3D_BufInfo *b, const void *data, ptrdiff_t stride, int n, unsigned long long);
void C3D_DrawArrays(int prim, int first, int count);
int C3D_FrameBegin(u8 flags); void C3D_FrameDrawOn(C3D_RenderTarget *t); void C3D_FrameEnd(u8 flags);
void GSPGPU_FlushDataCache(const void *addr, u32 size);
#endif
