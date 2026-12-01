#include "poe_ge_float.h"
float poe_ge_float24_to_float(uint32_t value){
 union {uint32_t bits;float value;} v;
 v.bits=(value&0x00FFFFFFu)<<8;
 return v.value;
}
