#include "poe_ge_citro3d.h"
#include <stdio.h>
#include <assert.h>
#include <math.h>
static PoeGePipelineVertex pv(float sx) { PoeGePipelineVertex v; memset(&v, 0, sizeof v); v.transformed.screen[0] = sx; v.transformed.screen[1] = 68.0f; v.color.a = 255; return v; }
static float want_x(float sx) { return sx / 240.0f - 1.0f; }
static void tri(PoeGeC3DRenderer *r, float sx) { PoeGePipelineVertex a = pv(sx), b = pv(sx + 1.0f), c = pv(sx + 2.0f); poe_ge_c3d_emit_triangle(r, &a, &b, &c); }
int main(void) {
  PoeGeC3DRenderer r; C3D_RenderTarget t; mock_reset_all();
  assert(poe_ge_c3d_init(&r, 64u));
  for (int frame = 0; frame < 2; frame++) {
    assert(poe_ge_c3d_begin_frame(&r, &t));
    assert((mock_last_frame_flags & C3D_FRAME_SYNCDRAW) != 0);
    tri(&r, 24.0f + frame * 5); assert(poe_ge_c3d_flush(&r));
    tri(&r, 120.0f + frame * 5); tri(&r, 130.0f + frame * 5); assert(poe_ge_c3d_flush(&r));
    tri(&r, 216.0f + frame * 5); assert(poe_ge_c3d_flush(&r));
    assert(poe_ge_c3d_end_frame(&r));
    assert(mock_result.n == 3);
#if POE_GE_DIAGNOSTIC_SYNTHETIC_TRIANGLE
    assert(fabsf(mock_result.first_x[0] - (-0.75f)) < 1e-6f);
#else
    assert(fabsf(mock_result.first_x[0] - want_x(24.0f + frame * 5)) < 1e-5f);
#endif
    assert(fabsf(mock_result.first_x[1] - want_x(120.0f + frame * 5)) < 1e-5f);
    assert(fabsf(mock_result.last_x[1] - want_x(132.0f + frame * 5)) < 1e-5f);
    assert(mock_result.count[1] == 6);
    assert(fabsf(mock_result.first_x[2] - want_x(216.0f + frame * 5)) < 1e-5f);
  }
  assert(poe_ge_c3d_begin_frame(&r, &t));
  for (int i = 0; i < 30; i++) { tri(&r, 24.0f + i); (void)poe_ge_c3d_flush(&r); }
  assert(r.vbo_overflow_triangles > 0 && r.vbo_cursor <= r.capacity);
  assert(poe_ge_c3d_end_frame(&r));
  poe_ge_c3d_destroy(&r);
  puts("poe_ge_citro3d VBO mock test: PASS");
  return 0;
}
