#include "poe_ge_primitive.h"
static uint32_t at(const uint16_t *idx,size_t i){return idx?(uint32_t)idx[i]:(uint32_t)i;}
PoeGePrimitiveResult poe_ge_assemble_triangles(PoeGePrimitiveType type,
 const uint16_t *indices,size_t count,uint32_t vertices,
 PoeGeTriangleFn emit,void *user,size_t *emitted){
 size_t i,total=0;
 if(emitted)*emitted=0;
 if(!emit||!emitted||count>UINT32_MAX)return POE_GE_PRIM_INVALID_ARGUMENT;
 if(type!=POE_GE_PRIM_TRIANGLES&&type!=POE_GE_PRIM_TRIANGLE_STRIP&&type!=POE_GE_PRIM_TRIANGLE_FAN)return POE_GE_PRIM_UNSUPPORTED;
 if(count<3u||(type==POE_GE_PRIM_TRIANGLES&&count%3u))return POE_GE_PRIM_BAD_COUNT;
 for(i=0;i<count;i++)if(at(indices,i)>=vertices)return POE_GE_PRIM_BAD_INDEX;
 total=type==POE_GE_PRIM_TRIANGLES?count/3u:count-2u;
 if(type==POE_GE_PRIM_TRIANGLES){
  for(i=0;i<count;i+=3u)emit(user,at(indices,i),at(indices,i+1u),at(indices,i+2u));
 }else if(type==POE_GE_PRIM_TRIANGLE_STRIP){
  for(i=0;i+2u<count;i++){
   uint32_t a=at(indices,i),b=at(indices,i+1u),c=at(indices,i+2u);
   if(i&1u){uint32_t t=a;a=b;b=t;}
   emit(user,a,b,c);
  }
 }else{
  uint32_t anchor=at(indices,0);
  for(i=1;i+1u<count;i++)emit(user,anchor,at(indices,i),at(indices,i+1u));
 }
 *emitted=total;return POE_GE_PRIM_OK;
}
