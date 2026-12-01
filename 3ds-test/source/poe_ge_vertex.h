#ifndef POE_GE_VERTEX_H
#define POE_GE_VERTEX_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t vtype;
    size_t stride,target_stride;
    size_t weight_offset, texcoord_offset, color_offset, normal_offset, position_offset;
    uint8_t weight_type, weight_count, index_type, texcoord_type, color_type, normal_type, position_type,morph_count;
} PoeGeVertexLayout;

typedef struct { float u, v; } PoeGeTexcoord;
typedef struct { float x, y, z; } PoeGeVec3;
typedef struct { uint8_t r, g, b, a; } PoeGeColor;

typedef enum {
    POE_GE_VERTEX_OK=0,
    POE_GE_VERTEX_INVALID_ARGUMENT=1,
    POE_GE_VERTEX_UNSUPPORTED_FORMAT=2,
    POE_GE_VERTEX_OUT_OF_BOUNDS=3
} PoeGeVertexResult;

/* PSP VTYPE layout calculator and safe single-vertex decoder.
 * Signed integer coordinates remain in their source numeric units; scaling
 * and PSP fixed-point interpretation belong to the game/profile layer.
 */
PoeGeVertexResult poe_ge_vertex_layout(uint32_t vtype, PoeGeVertexLayout *out);
PoeGeVertexResult poe_ge_decode_weights(const PoeGeVertexLayout *layout,
                                       const uint8_t *vertex_data, size_t data_size,
                                       size_t vertex_index, float *out_weights,
                                       size_t weight_capacity);
PoeGeVertexResult poe_ge_decode_indices(const PoeGeVertexLayout *layout,
                                       const uint8_t *index_data, size_t data_size,
                                       size_t index_count, uint32_t vertex_count,
                                       uint16_t *out_indices);
PoeGeVertexResult poe_ge_decode_morph_vertex(const PoeGeVertexLayout *layout,const uint8_t *data,size_t data_size,size_t vertex_index,const float morph_weights[8],PoeGeTexcoord *texcoord,PoeGeColor *color,PoeGeVec3 *normal,PoeGeVec3 *position,float *out_weights,size_t weight_capacity);
PoeGeVertexResult poe_ge_decode_vertex(const PoeGeVertexLayout *layout,
                                       const uint8_t *data, size_t data_size,
                                       size_t vertex_index,
                                       PoeGeTexcoord *texcoord,
                                       PoeGeColor *color,
                                       PoeGeVec3 *normal,
                                       PoeGeVec3 *position);
#ifdef __cplusplus
}
#endif
#endif
