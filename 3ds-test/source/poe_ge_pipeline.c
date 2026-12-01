#include "poe_ge_pipeline.h"
#include "poe_ge_primitive.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define MAX_VERTEX_STRIDE 128u
#define MAX_CLIP_VERTICES 12u
typedef struct {
 const PoeGeState *state;const PoeGumMatrix *mvp;const PoeGeViewport *viewport;
 PoeGeMemoryReadFn read_memory;void *memory_user;PoeGePipelineTriangleFn emit;void *emit_user;
 PoeGePipelineReport *report;PoeGePipelineResult result;
} DrawContext;
static int add_address(uint32_t base,size_t offset,uint32_t*out){
 uint64_t value=(uint64_t)base+(uint64_t)offset;if(value>0xFFFFFFFFull)return 0;*out=(uint32_t)value;return 1;
}
static int apply_skinning(const PoeGeMatrixState *matrices,const PoeGeVertexLayout *layout,
 PoeGeVec3 *position,PoeGeVec3 *normal,const float *weights,uint8_t count){
 float p[3]={position->x,position->y,position->z},n[3]={normal->x,normal->y,normal->z};
 float outp[3]={0,0,0},outn[3]={0,0,0};unsigned b,c;
 if(!count)return 1;
 if(count>POE_GE_BONE_COUNT)return 0;
 for(b=0;b<count;b++){
  const PoeGumMatrix*m=&matrices->bones[b];float w=weights[b];
  if(!isfinite(w))return 0;
  for(c=0;c<3;c++){
   float wt=m->m[12u+c]*w;
   float wx=m->m[c]*w,wy=m->m[4u+c]*w,wz=m->m[8u+c]*w;
   outp[c]+=wt;outp[c]+=p[0]*wx;outp[c]+=p[1]*wy;outp[c]+=p[2]*wz;
   if(layout->normal_type){
    outn[c]+=n[0]*wx;outn[c]+=n[1]*wy;outn[c]+=n[2]*wz;
   }
  }
 }
 for(c=0;c<3;c++)if(!isfinite(outp[c])||(layout->normal_type&&!isfinite(outn[c])))return 0;
 position->x=outp[0];position->y=outp[1];position->z=outp[2];
 if(layout->normal_type){normal->x=outn[0];normal->y=outn[1];normal->z=outn[2];}
 return 1;
}
static int decode_one(DrawContext*c,uint32_t index,PoeGePipelineVertex*out){
 uint8_t bytes[MAX_VERTEX_STRIDE];uint32_t address;PoeGeVec3 position;
 const PoeGeVertexLayout*l=&c->state->vertex_layout;
 memset(out,0,sizeof(*out));out->color.r=out->color.g=out->color.b=out->color.a=255u;
 if(l->stride>MAX_VERTEX_STRIDE||!add_address(c->state->vertex_address,(size_t)index*l->stride,&address))return 0;
 if(!c->read_memory(c->memory_user,address,bytes,l->stride))return 0;
 if(poe_ge_decode_vertex(l,bytes,l->stride,0,&out->texcoord,&out->color,&out->normal,&position)!=POE_GE_VERTEX_OK)return 0;
 out->weight_count=l->weight_type?l->weight_count:0u;
 if(out->weight_count>POE_GE_BONE_COUNT||poe_ge_decode_weights(l,bytes,l->stride,0,out->weights,POE_GE_BONE_COUNT)!=POE_GE_VERTEX_OK)return 0;
 if(out->weight_count&&!apply_skinning(&c->state->matrices,l,&position,&out->normal,out->weights,out->weight_count))return -1;
 {
  float p[3]={position.x,position.y,position.z};
  if(poe_ge_transform_vertex(c->mvp,c->viewport,p,&out->transformed)!=POE_GE_TRANSFORM_OK)return -1;
 }
 c->report->vertices_decoded++;return 1;
}
static float plane_distance(const PoeGePipelineVertex*v,unsigned plane){
 const float*x=v->transformed.clip;
 switch(plane){case 0:return x[0]+x[3];case 1:return x[3]-x[0];case 2:return x[1]+x[3];case 3:return x[3]-x[1];case 4:return x[2]+x[3];default:return x[3]-x[2];}
}
static float lerpf(float a,float b,float t){return a+(b-a)*t;}
static uint8_t lerp_u8(uint8_t a,uint8_t b,float t){
 float v=lerpf((float)a,(float)b,t);if(v<0)v=0;if(v>255)v=255;return (uint8_t)lroundf(v);
}
static void interpolate_vertex(PoeGePipelineVertex*out,const PoeGePipelineVertex*a,const PoeGePipelineVertex*b,float t){
 unsigned i;memset(out,0,sizeof(*out));
 for(i=0;i<4;i++)out->transformed.clip[i]=lerpf(a->transformed.clip[i],b->transformed.clip[i],t);
 out->texcoord.u=lerpf(a->texcoord.u,b->texcoord.u,t);out->texcoord.v=lerpf(a->texcoord.v,b->texcoord.v,t);
 out->color.r=lerp_u8(a->color.r,b->color.r,t);out->color.g=lerp_u8(a->color.g,b->color.g,t);
 out->color.b=lerp_u8(a->color.b,b->color.b,t);out->color.a=lerp_u8(a->color.a,b->color.a,t);
 out->normal.x=lerpf(a->normal.x,b->normal.x,t);out->normal.y=lerpf(a->normal.y,b->normal.y,t);
 out->normal.z=lerpf(a->normal.z,b->normal.z,t);
 out->weight_count=a->weight_count<b->weight_count?a->weight_count:b->weight_count;
 for(i=0;i<out->weight_count;i++)out->weights[i]=lerpf(a->weights[i],b->weights[i],t);
}
static int finish_clip_vertex(PoeGePipelineVertex*v,const PoeGeViewport*vp){
 float w=v->transformed.clip[3];unsigned i;uint8_t code=0;
 if(!isfinite(w)||fabsf(w)<1.0e-8f)return 0;
 for(i=0;i<3;i++){v->transformed.ndc[i]=v->transformed.clip[i]/w;if(!isfinite(v->transformed.ndc[i]))return 0;}
 if(v->transformed.ndc[0]<-1)code|=1u;
 if(v->transformed.ndc[0]>1)code|=2u;
 if(v->transformed.ndc[1]<-1)code|=4u;
 if(v->transformed.ndc[1]>1)code|=8u;
 if(v->transformed.ndc[2]<-1)code|=16u;
 if(v->transformed.ndc[2]>1)code|=32u;
 v->transformed.clip_code=code;
 v->transformed.screen[0]=vp->offset_x+vp->scale_x*v->transformed.ndc[0];
 v->transformed.screen[1]=vp->offset_y-vp->scale_y*v->transformed.ndc[1];
 v->transformed.screen[2]=vp->offset_z+vp->scale_z*v->transformed.ndc[2];
 for(i=0;i<3;i++)if(!isfinite(v->transformed.screen[i]))return 0;
 return 1;
}
static void clip_and_emit(DrawContext*c,const PoeGePipelineVertex*va,const PoeGePipelineVertex*vb,const PoeGePipelineVertex*vc){
 PoeGePipelineVertex a[MAX_CLIP_VERTICES],b[MAX_CLIP_VERTICES];size_t n=3;unsigned plane;size_t i;int clipped=0;
 c->report->triangles_processed++;
 a[0]=*va;a[1]=*vb;a[2]=*vc;
 for(plane=0;plane<6;plane++){
  size_t outn=0;
  for(i=0;i<n;i++){
   const PoeGePipelineVertex*cur=&a[i];const PoeGePipelineVertex*prev=&a[(i+n-1u)%n];
   float dc=plane_distance(cur,plane),dp=plane_distance(prev,plane);
   int inc=dc>=0.0f,inp=dp>=0.0f;
   if(!inc||!inp)clipped=1;
   if(inc!=inp){
    float denom=dp-dc,t;
    if(fabsf(denom)<1.0e-20f){c->result=POE_GE_PIPELINE_TRANSFORM_ERROR;return;}
    t=dp/denom;
    if(outn>=MAX_CLIP_VERTICES){c->result=POE_GE_PIPELINE_DECODE_ERROR;return;}
    interpolate_vertex(&b[outn++],prev,cur,t);
   }
   if(inc){if(outn>=MAX_CLIP_VERTICES){c->result=POE_GE_PIPELINE_DECODE_ERROR;return;}b[outn++]=*cur;}
  }
  n=outn;
  if(n<3u)break;
  memcpy(a,b,n*sizeof(a[0]));
 }
 if(n<3u){if(clipped)c->report->triangles_clipped++;c->report->triangles_discarded++;return;}
 if(clipped)c->report->triangles_clipped++;
 for(i=1;i+1u<n;i++){
  if(!finish_clip_vertex(&a[0],c->viewport)||!finish_clip_vertex(&a[i],c->viewport)||!finish_clip_vertex(&a[i+1u],c->viewport)){
   c->result=POE_GE_PIPELINE_TRANSFORM_ERROR;return;
  }
  c->emit(c->emit_user,&a[0],&a[i],&a[i+1u]);c->report->triangles_emitted++;
 }
}
static void emit_indices(void*user,uint32_t a,uint32_t b,uint32_t d){
 DrawContext*c=(DrawContext*)user;PoeGePipelineVertex va,vb,vd;int ra,rb,rd;
 if(c->result!=POE_GE_PIPELINE_OK)return;
 ra=decode_one(c,a,&va);rb=decode_one(c,b,&vb);rd=decode_one(c,d,&vd);
 if(ra<0||rb<0||rd<0){c->result=POE_GE_PIPELINE_TRANSFORM_ERROR;return;}
 if(!ra||!rb||!rd){c->result=POE_GE_PIPELINE_MEMORY_FAULT;return;}
 clip_and_emit(c,&va,&vb,&vd);
}
PoeGePipelineResult poe_ge_pipeline_draw(const PoeGeState*s,const PoeGumMatrix*m,
 const PoeGeViewport*v,PoeGeMemoryReadFn read,void*memory_user,PoeGePipelineTriangleFn emit,
 void*emit_user,PoeGePipelineReport*out){
 uint8_t*raw=0;uint16_t*indices=0;size_t bytes=0,count,triangles_expected=0;uint32_t max_vertices;
 PoeGePrimitiveResult assembled;DrawContext context;PoeGePipelineResult result;
 if(!s||!m||!v||!read||!emit||!out)return POE_GE_PIPELINE_INVALID_ARGUMENT;
 memset(out,0,sizeof(*out));
 if(!s->has_vertex_address||!s->has_vertex_type||!s->has_primitive||!s->vertex_layout_valid||
    s->vertex_layout.stride==0u||s->vertex_layout.stride>MAX_VERTEX_STRIDE||s->primitive_count<3u)
  return POE_GE_PIPELINE_BAD_STATE;
 if(s->primitive_type<POE_GE_PRIM_TRIANGLES||s->primitive_type>POE_GE_PRIM_TRIANGLE_FAN)
  return POE_GE_PIPELINE_UNSUPPORTED_PRIMITIVE;
 count=s->primitive_count;
 if(s->vertex_layout.index_type){
  if(!s->has_index_address)return POE_GE_PIPELINE_BAD_STATE;
  bytes=count*(s->vertex_layout.index_type==1u?1u:2u);
  raw=(uint8_t*)malloc(bytes);if(!raw)return POE_GE_PIPELINE_MEMORY_FAULT;
  if(!read(memory_user,s->index_address,raw,bytes)){free(raw);return POE_GE_PIPELINE_MEMORY_FAULT;}
  max_vertices=s->vertex_layout.index_type==1u?256u:65536u;
 }else max_vertices=(uint32_t)count;
 indices=(uint16_t*)malloc(count*sizeof(uint16_t));if(!indices){free(raw);return POE_GE_PIPELINE_MEMORY_FAULT;}
 if(poe_ge_decode_indices(&s->vertex_layout,raw,bytes,count,max_vertices,indices)!=POE_GE_VERTEX_OK){
  free(raw);free(indices);return POE_GE_PIPELINE_DECODE_ERROR;
 }
 free(raw);out->indices_decoded=count;
 context.state=s;context.mvp=m;context.viewport=v;context.read_memory=read;context.memory_user=memory_user;
 context.emit=emit;context.emit_user=emit_user;context.report=out;context.result=POE_GE_PIPELINE_OK;
 assembled=poe_ge_assemble_triangles((PoeGePrimitiveType)s->primitive_type,indices,count,max_vertices,
  emit_indices,&context,&triangles_expected);
 free(indices);
 if(assembled!=POE_GE_PRIM_OK)result=POE_GE_PIPELINE_DECODE_ERROR;
 else {result=context.result;if(result==POE_GE_PIPELINE_OK&&out->triangles_processed!=triangles_expected)result=POE_GE_PIPELINE_DECODE_ERROR;}
 return result;
}
