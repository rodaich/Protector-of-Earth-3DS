#ifndef MOCK_POE_GE_STATE_H
#define MOCK_POE_GE_STATE_H
#include <stdint.h>
#include "poe_psp_gum.h"
typedef struct {
  int scissor_valid; unsigned scissor_x1, scissor_y1, scissor_x2, scissor_y2;
  uint8_t clear_mode,clear_mask;
  int depth_test_enabled; unsigned depth_function; int depth_write_disabled;
  int alpha_test_enabled; unsigned alpha_test_mask, alpha_test_function, alpha_test_reference;
  int alpha_blend_enabled; unsigned blend_source_factor, blend_destination_factor, blend_equation;
  int has_texture_function; unsigned texture_function; int has_texture_env_color; unsigned texture_env_color;
  unsigned texture_filter, texture_wrap; int viewport_valid; unsigned near_z, far_z;
  struct { float offset_z, scale_z; } viewport;
  struct { PoeGumMatrix texgen; } matrices;
} PoeGeState;
#endif
