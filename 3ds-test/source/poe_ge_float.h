#ifndef POE_GE_FLOAT_H
#define POE_GE_FLOAT_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* GE command payloads store the high 24 bits of IEEE-754 binary32. */
float poe_ge_float24_to_float(uint32_t value);
/* Round binary32 to GE 24-bit precision, nearest-even; preserve NaN/Inf. */
float poe_ge_float24_round(float value);
#ifdef __cplusplus
}
#endif
#endif
