#ifndef POE_GE_PIPELINE_H
#define POE_GE_PIPELINE_H
#include <stddef.h>
#include <stdint.h>
#include "poe_ge_state.h"
#include "poe_ge_transform.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef int (*PoeGeMemoryReadFn)(void *user,uint32_t address,void *destination,size_t size);
typedef struct {
 PoeGeTransformedVertex transformed;
 PoeGeTexcoord texcoord;
 PoeGeColor color;
 PoeGeVec3 normal;
 float weights[8];
 uint8_t weight_count;
} PoeGePipelineVertex;
typedef void (*PoeGePipelineTriangleFn)(void *user,const PoeGePipelineVertex *a,
 const PoeGePipelineVertex *b,const PoeGePipelineVertex *c);
typedef struct { size_t indices_decoded,vertices_decoded,triangles_processed,triangles_emitted,triangles_clipped,triangles_discarded; } PoeGePipelineReport;
typedef enum {
 POE_GE_PIPELINE_OK=0,POE_GE_PIPELINE_INVALID_ARGUMENT=1,
 POE_GE_PIPELINE_BAD_STATE=2,POE_GE_PIPELINE_MEMORY_FAULT=3,
 POE_GE_PIPELINE_DECODE_ERROR=4,POE_GE_PIPELINE_UNSUPPORTED_PRIMITIVE=5,
 POE_GE_PIPELINE_TRANSFORM_ERROR=6
} PoeGePipelineResult;
/* CPU geometry stage: resolves state addresses, decodes indices/attributes,
 * applies MVP+viewport, clips against all six homogeneous planes, and emits
 * transformed triangles. PICA200 submission remains a separate stage.
 */
PoeGePipelineResult poe_ge_pipeline_draw(const PoeGeState *state,const PoeGumMatrix *mvp,
 const PoeGeViewport *viewport,PoeGeMemoryReadFn read_memory,void *memory_user,
 PoeGePipelineTriangleFn emit,void *emit_user,PoeGePipelineReport *report);
#ifdef __cplusplus
}
#endif
#endif
