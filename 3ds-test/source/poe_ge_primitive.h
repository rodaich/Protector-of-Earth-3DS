#ifndef POE_GE_PRIMITIVE_H
#define POE_GE_PRIMITIVE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef void (*PoeGeTriangleFn)(void *user,uint32_t a,uint32_t b,uint32_t c);
typedef enum {
 POE_GE_PRIM_TRIANGLES=3,
 POE_GE_PRIM_TRIANGLE_STRIP=4,
 POE_GE_PRIM_TRIANGLE_FAN=5
} PoeGePrimitiveType;
typedef enum {
 POE_GE_PRIM_OK=0,
 POE_GE_PRIM_INVALID_ARGUMENT=1,
 POE_GE_PRIM_UNSUPPORTED=2,
 POE_GE_PRIM_BAD_INDEX=3,
 POE_GE_PRIM_BAD_COUNT=4
} PoeGePrimitiveResult;
/* Validates the complete source before emitting any triangle callback. */
PoeGePrimitiveResult poe_ge_assemble_triangles(PoeGePrimitiveType type,
 const uint16_t *indices,size_t index_count,uint32_t vertex_count,
 PoeGeTriangleFn emit,void *user,size_t *triangles_emitted);
#ifdef __cplusplus
}
#endif
#endif
