#ifndef POE_GE_FLOAT_H
#define POE_GE_FLOAT_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* GE command payload stores the high 24 bits of an IEEE-754 binary32 value. */
float poe_ge_float24_to_float(uint32_t value);
/* Round a binary32 intermediate to the GE's 24-bit register precision using
 * round-to-nearest, ties-to-even. NaN/Inf payloads are preserved.
 */
float poe_ge_float24_round(float value);
#ifdef __cplusplus
}
#endif
#endif
