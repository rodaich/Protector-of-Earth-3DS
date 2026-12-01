#include "poe_ge_float.h"
float poe_ge_float24_to_float(uint32_t value){
 union {uint32_t bits;float value;} v;
 v.bits=(value&0x00FFFFFFu)<<8;
 return v.value;
}
float poe_ge_float24_round(float value){
 union {uint32_t bits;float value;} v;
 v.value=value;
 if((v.bits&0x7F800000u)==0x7F800000u)return value;
 v.bits+=0x7Fu+((v.bits>>8u)&1u);
 v.bits&=0xFFFFFF00u;
 return v.value;
}
