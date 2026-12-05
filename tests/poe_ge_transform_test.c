#include "poe_ge_transform.h"
#include <assert.h>
#include <math.h>
#include <string.h>
int main(void){
 PoeGumMatrix m;PoeGeViewport v={100,80,0.5f,160,120,0.5f};PoeGeTransformedVertex o;float p[3]={0,0,0};
 poe_gum_identity(&m);
 assert(poe_ge_transform_vertex(&m,&v,p,&o)==POE_GE_TRANSFORM_OK);
 assert(fabsf(o.screen[0]-160)<1e-5f&&fabsf(o.screen[1]-120)<1e-5f&&fabsf(o.screen[2]-0.5f)<1e-5f);
 p[0]=2;assert(poe_ge_transform_vertex(&m,&v,p,&o)==POE_GE_TRANSFORM_OK);assert(o.clip_code&2u);
 p[0]=0;m.m[15]=0;assert(poe_ge_transform_vertex(&m,&v,p,&o)==POE_GE_TRANSFORM_BAD_W);
 m.m[15]=1;m.m[0]=NAN;assert(poe_ge_transform_vertex(&m,&v,p,&o)==POE_GE_TRANSFORM_NONFINITE);
 assert(poe_ge_transform_vertex(0,&v,p,&o)==POE_GE_TRANSFORM_INVALID_ARGUMENT);
 return 0;
}
