#ifndef POE_GE_MORPH_H
#define POE_GE_MORPH_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Blends PSP morph-target attribute streams. weights[] are GE MORPHWEIGHT
 * values; each target contributes independently (no implicit normalization).
 */
int poe_ge_morph_blend(const float *targets,size_t target_count,size_t components,
 const float *weights,float *out);
#ifdef __cplusplus
}
#endif
#endif
