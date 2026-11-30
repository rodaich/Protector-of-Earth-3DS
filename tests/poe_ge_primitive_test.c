#include "poe_ge_primitive.h"
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
typedef struct{uint32_t v[24];size_t n;} Out;
static void emit(void*u,uint32_t a,uint32_t b,uint32_t c){Out*o=u;o->v[o->n++]=a;o->v[o->n++]=b;o->v[o->n++]=c;}
int main(void){
 Out o={{0},0};size_t n=0;uint16_t ix[]={4,3,2,1,0};
 assert(poe_ge_assemble_triangles(POE_GE_PRIM_TRIANGLES,ix,3,5,emit,&o,&n)==POE_GE_PRIM_OK);assert(n==1&&o.v[0]==4&&o.v[1]==3&&o.v[2]==2);
 o.n=0;assert(poe_ge_assemble_triangles(POE_GE_PRIM_TRIANGLE_STRIP,ix,4,5,emit,&o,&n)==POE_GE_PRIM_OK);assert(n==2);
 assert(o.v[0]==4&&o.v[1]==3&&o.v[2]==2);assert(o.v[3]==2&&o.v[4]==3&&o.v[5]==1);
 o.n=0;assert(poe_ge_assemble_triangles(POE_GE_PRIM_TRIANGLE_FAN,ix,4,5,emit,&o,&n)==POE_GE_PRIM_OK);assert(n==2&&o.v[0]==4&&o.v[1]==3&&o.v[2]==2);
 o.n=0;assert(poe_ge_assemble_triangles(POE_GE_PRIM_TRIANGLES,0,6,6,emit,&o,&n)==POE_GE_PRIM_OK);assert(n==2&&o.v[3]==3);
 o.n=0;assert(poe_ge_assemble_triangles(POE_GE_PRIM_TRIANGLES,ix,3,2,emit,&o,&n)==POE_GE_PRIM_BAD_INDEX);assert(o.n==0);
 assert(poe_ge_assemble_triangles(POE_GE_PRIM_TRIANGLES,ix,4,5,emit,&o,&n)==POE_GE_PRIM_BAD_COUNT);
 assert(poe_ge_assemble_triangles((PoeGePrimitiveType)1,ix,3,5,emit,&o,&n)==POE_GE_PRIM_UNSUPPORTED);
 return 0;
}
