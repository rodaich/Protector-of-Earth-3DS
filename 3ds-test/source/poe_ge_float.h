#ifndef POE_GE_FLOAT_H
#define POE_GE_FLOAT_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* PSP GE command floats carry the high 24 bits of an IEEE-754 single. */
float poe_ge_float24_to_float(uint32_t value);
#ifdef __cplusplus
}
#endif
#endif
