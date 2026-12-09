#include "poe_ge_citro3d.h"
#include <stdio.h>
#include <assert.h>
#include <math.h>
static PoeGePipelineVertex pv(float sx) { PoeGePipelineVertex v; memset(&v, 0, sizeof v); v.transformed.screen[0] = sx; v.transformed.screen[1] = 68.0f; v.color.a = 255; return v; }
static float want_x(float sx) { return sx / 240.0f - 1.0f; }
static void tri(PoeGeC3DRenderer *r, float sx) { PoeGePipelineVertex a = pv(sx), b = pv(sx + 1.0f), c = pv(sx + 2.0f); poe_ge_c3d_emit_triangle(r, &a, &b, &c); }
static void test_math(void) {
  float seen[8][4][2];
  for (int m = 0; m < 8; m++) {
    const float c[4][2] = {{-1,1},{1,1},{-1,-1},{1,-1}};
    for (int k = 0; k < 4; k++) poe_ge_c3d_ndc_to_target(m,c[k][0],c[k][1],&seen[m][k][0],&seen[m][k][1]);
    for (int p = 0; p < m; p++) { int same=1; for (int k=0;k<4;k++) if(seen[m][k][0]!=seen[p][k][0]||seen[m][k][1]!=seen[p][k][1]) same=0; assert(!same); }
  }
  float x,y;
  poe_ge_c3d_ndc_to_target(0,0.3f,0.7f,&x,&y); assert(x==0.3f&&y==0.7f);
  poe_ge_c3d_ndc_to_target(5,0.3f,0.7f,&x,&y); assert(x==0.7f&&y==-0.3f);
  float prev=1.0f;
  for(int i=0;i<=65535;i+=4093){float z=poe_ge_c3d_depth_to_clip((float)i);assert(z<0.0f&&z>-1.0f&&z<prev);prev=z;}
  assert(poe_ge_c3d_depth_to_clip(-5.0f)==poe_ge_c3d_depth_to_clip(0.0f));
  assert(poe_ge_c3d_depth_to_clip(1e9f)==poe_ge_c3d_depth_to_clip(65535.0f));
  assert(poe_ge_c3d_depth_to_clip(NAN)==poe_ge_c3d_depth_to_clip(0.0f));
}
int main(void) {
  test_math();
  PoeGeC3DRenderer r; C3D_RenderTarget t; mock_reset_all();
  assert(poe_ge_c3d_init(&r,64u)); poe_ge_c3d_set_tilt_mode(&r,0);
  for(int frame=0;frame<2;frame++){
    assert(poe_ge_c3d_begin_frame(&r,&t));
    assert((mock_last_frame_flags&C3D_FRAME_SYNCDRAW)!=0);
    tri(&r,24.0f+frame*5); assert(poe_ge_c3d_flush(&r));
    tri(&r,120.0f+frame*5); tri(&r,130.0f+frame*5); assert(poe_ge_c3d_flush(&r));
    tri(&r,216.0f+frame*5); assert(poe_ge_c3d_flush(&r));
    assert(poe_ge_c3d_end_frame(&r));
    assert((mock_last_end_flags&GX_CMDLIST_FLUSH)!=0);
    assert(mock_result.n==3);
#if POE_GE_DIAGNOSTIC_ORIENTATION
    assert(mock_result.count[0]==12);
#elif POE_GE_DIAGNOSTIC_SYNTHETIC_TRIANGLE
    assert(fabsf(mock_result.first_x[0]-(-0.75f))<1e-6f);
#else
    assert(fabsf(mock_result.first_x[0]-want_x(24.0f+frame*5))<1e-5f);
#endif
    assert(fabsf(mock_result.first_x[1]-want_x(120.0f+frame*5))<1e-5f);
    assert(fabsf(mock_result.last_x[1]-want_x(132.0f+frame*5))<1e-5f);
    assert(mock_result.count[1]==6);
    assert(fabsf(mock_result.first_x[2]-want_x(216.0f+frame*5))<1e-5f);
  }
  assert(poe_ge_c3d_begin_frame(&r,&t));
  for(int i=0;i<30;i++){tri(&r,24.0f+i);(void)poe_ge_c3d_flush(&r);}
  assert(r.vbo_overflow_triangles>0&&r.vbo_cursor<=r.capacity);
  assert(poe_ge_c3d_end_frame(&r));
  assert(r.prof_convert_ticks>0&&r.prof_flush_ticks>0&&r.prof_end_frame_ticks>0&&r.prof_frames>=3);
  poe_ge_c3d_destroy(&r);
  puts("poe_ge_citro3d VBO/orientation/profile mock test: PASS");
  return 0;
}
