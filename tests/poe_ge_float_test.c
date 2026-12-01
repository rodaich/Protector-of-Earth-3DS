#include "poe_ge_float.h"
#include <assert.h>
#include <math.h>
int main(void){
 assert(fabsf(poe_ge_float24_to_float(0x3F8000u)-1.0f)<1e-6f);
 assert(fabsf(poe_ge_float24_to_float(0xBF8000u)+1.0f)<1e-6f);
 assert(fabsf(poe_ge_float24_to_float(0x3F0000u)-0.5f)<1e-6f);
 assert(fabsf(poe_ge_float24_to_float(0xC02000u)+2.5f)<1e-6f);
 {union{uint32_t u;float f;}a,b;a.u=0x3F800080u;b.f=poe_ge_float24_round(a.f);assert(b.u==0x3F800000u);}
 {union{uint32_t u;float f;}a,b;a.u=0x3F800180u;b.f=poe_ge_float24_round(a.f);assert(b.u==0x3F800200u);}
 assert(isinf(poe_ge_float24_round(INFINITY)));
 assert(isnan(poe_ge_float24_round(NAN)));
 return 0;
}
