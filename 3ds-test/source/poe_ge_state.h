#ifndef POE_GE_STATE_H
#define POE_GE_STATE_H
#include <stdint.h>
#include "poe_ge_address.h"
#include "poe_ge_vertex.h"
#include "poe_ge_transform.h"
#include "poe_ge_matrix.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
 uint32_t vertex_address,index_address,vertex_type,primitive_type,primitive_count;
 int has_vertex_address,has_index_address,has_vertex_type,has_primitive,vertex_layout_valid;
 PoeGeVertexLayout vertex_layout;
 PoeGeViewport viewport;
 uint8_t viewport_valid_mask;
 int viewport_valid;
 PoeGeMatrixState matrices;
 float morph_weights[8];
 uint8_t morph_weight_valid_mask;
 uint16_t scissor_x1,scissor_y1,scissor_x2,scissor_y2,near_z,far_z;
 uint8_t scissor_valid_mask,depth_range_valid_mask;
 int scissor_valid,depth_range_valid;
 uint8_t clear_mode,clear_mask; /* GE 0xD3: bit0 enable, bits 8..10 RGB/alpha/depth */
 uint8_t depth_test_enabled,depth_function,depth_write_disabled;
 uint8_t alpha_test_enabled,alpha_test_function,alpha_test_reference,alpha_test_mask;
 uint8_t alpha_blend_enabled,blend_equation,blend_source_factor,blend_destination_factor;
 uint32_t texture_base[8],texture_buffer_width[8],texture_size[8];
 uint32_t clut_base,clut_buffer_width,texture_map_mode,texture_pixel_format;
 uint8_t clut_shift,clut_mask,clut_start,clut_csm;
 uint32_t clut_load,clut_format,texture_filter,texture_wrap,texture_function,texture_env_color;
 int has_texture_env_color;
 uint8_t texture_base_valid,texture_width_valid,texture_size_valid;
 int has_clut_base,has_clut_buffer_width,has_texture_map_mode,has_texture_pixel_format;
 int has_clut_load,has_clut_format,has_texture_filter,has_texture_wrap,has_texture_function;
} PoeGeState;
typedef enum { POE_GE_STATE_OK=0, POE_GE_STATE_INVALID_ARGUMENT=1, POE_GE_STATE_BAD_ADDRESS=2 } PoeGeStateResult;
void poe_ge_state_reset(PoeGeState *state);
PoeGeStateResult poe_ge_state_command(PoeGeState *state,const PoeGeAddressState *addresses,uint8_t opcode,uint32_t payload);
#ifdef __cplusplus
}
#endif
#endif
