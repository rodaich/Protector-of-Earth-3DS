#ifndef POE_GE_TRANSFORM_H
#define POE_GE_TRANSFORM_H
#include <stdint.h>
#include "poe_psp_gum.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { float scale_x,scale_y,scale_z,offset_x,offset_y,offset_z; } PoeGeViewport;
typedef struct { float clip[4],ndc[3],screen[3]; uint8_t clip_code; } PoeGeTransformedVertex;
typedef enum { POE_GE_TRANSFORM_OK=0,POE_GE_TRANSFORM_INVALID_ARGUMENT=1,POE_GE_TRANSFORM_BAD_W=2,POE_GE_TRANSFORM_NONFINITE=3 } PoeGeTransformResult;
/* Uses an already-combined projection*view*model matrix. Viewport mapping is
 * explicit because GE viewport registers must be decoded from the command state. */
PoeGeTransformResult poe_ge_transform_vertex(const PoeGumMatrix *mvp,const PoeGeViewport *viewport,
 const float position[3],PoeGeTransformedVertex *out);
#ifdef __cplusplus
}
#endif
#endif
