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
} PoeGeState;
typedef enum { POE_GE_STATE_OK=0,POE_GE_STATE_INVALID_ARGUMENT=1,POE_GE_STATE_BAD_ADDRESS=2 } PoeGeStateResult;
void poe_ge_state_reset(PoeGeState *state);
PoeGeStateResult poe_ge_state_command(PoeGeState *state,const PoeGeAddressState *addresses,
 uint8_t opcode,uint32_t payload);
#ifdef __cplusplus
}
#endif
#endif
