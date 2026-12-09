#include "citro3d.h"
#include <stdio.h>
mock_gpu_result_t mock_result; int mock_last_frame_flags = -1; int mock_last_end_flags = -1;
static unsigned char *vbo_live, *vbo_ram; static size_t vbo_size;
static mock_buf_t cur_buf; static mock_draw_t draws[256]; static int ndraws; static int in_frame;
void *linearAlloc(size_t n) { vbo_live = calloc(1, n); vbo_ram = calloc(1, n); vbo_size = n; return vbo_live; }
void linearFree(void *p) { (void)p; free(vbo_live); free(vbo_ram); vbo_live = vbo_ram = NULL; }
void mock_reset_all(void) { ndraws = 0; in_frame = 0; mock_last_end_flags = -1; memset(&mock_result, 0, sizeof mock_result); }
C3D_BufInfo *C3D_GetBufInfo(void) { static C3D_BufInfo b; return &b; }
void BufInfo_Init(C3D_BufInfo *b) { (void)b; memset(&cur_buf, 0, sizeof cur_buf); }
int BufInfo_Add(C3D_BufInfo *b, const void *d, ptrdiff_t s, int n, unsigned long long p) { (void)b; (void)n; (void)p; cur_buf.live = d; cur_buf.stride = (size_t)s; return 0; }
void C3D_DrawArrays(int prim, int first, int count) { (void)prim; if (ndraws < 256) { draws[ndraws].live = cur_buf.live; draws[ndraws].first = first; draws[ndraws].count = count; ndraws++; } }
int C3D_FrameBegin(u8 flags) { if (in_frame) return 0; in_frame = 1; mock_last_frame_flags = flags; ndraws = 0; return 1; }
void C3D_FrameDrawOn(C3D_RenderTarget *t) { (void)t; }
void GSPGPU_FlushDataCache(const void *addr, u32 size) {
  size_t off = (size_t)((const unsigned char *)addr - vbo_live);
  if (off + size <= vbo_size) memcpy(vbo_ram + off, addr, size);
}
void C3D_FrameEnd(u8 flags) {
  mock_last_end_flags = flags; mock_result.n = 0;
  for (int i = 0; i < ndraws && i < 8; i++) {
    size_t off = (size_t)((const unsigned char *)draws[i].live - vbo_live);
    const float *v = (const float *)(vbo_ram + off);
    mock_result.first_x[i] = v[0]; mock_result.last_x[i] = v[(draws[i].count - 1) * 9];
    mock_result.count[i] = draws[i].count; mock_result.n++;
  }
  ndraws = 0; in_frame = 0;
}
