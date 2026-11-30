#include "poe_ge_pipeline.h"
#include <stdlib.h>
#include <string.h>
#define MAX_VERTEX_STRIDE 128u
typedef struct {
 const PoeGeState *state;const PoeGumMatrix *mvp;const PoeGeViewport *viewport;
 PoeGeMemoryReadFn read_memory;void *memory_user;PoeGePipelineTriangleFn emit;void *emit_user;
 PoeGePipelineReport *report;PoeGePipelineResult result;
} DrawContext;
static int add_address(uint32_t base,size_t offset,uint32_t*out){
 uint64_t value=(uint64_t)base+(uint64_t)offset;if(value>0xFFFFFFFFull)return 0;*out=(uint32_t)value;return 1;
}
static int decode_one(DrawContext*c,uint32_t index,PoeGePipelineVertex*out){
 uint8_t bytes[MAX_VERTEX_STRIDE];uint32_t address;const PoeGeVertexLayout*l=&c->state->vertex_layout;
 memset(out,0,sizeof(*out));out->color.r=out->color.g=out->color.b=out->color.a=255u;
 if(l->stride>MAX_VERTEX_STRIDE||!add_address(c->state->vertex_address,(size_t)index*l->stride,&address))return 0;
 if(!c->read_memory(c->memory_user,address,bytes,l->stride))return 0;
 if(poe_ge_decode_vertex(l,bytes,l->stride,0,&out->texcoord,&out->color,&out->normal, (PoeGeVec3*)bytes)!=POE_GE_VERTEX_OK)return 0;
 /* Position is decoded separately into a local object-space vector. */
 {
  PoeGeVec3 position;
  if(poe_ge_decode_vertex(l,bytes,l->stride,0,0,0,0,&position)!=POE_GE_VERTEX_OK)return 0;
  {
   float p[3]={position.x,position.y,position.z};
   if(poe_ge_transform_vertex(c->mvp,c->viewport,p,&out->transformed)!=POE_GE_TRANSFORM_OK)return -1;
  }
 }
 out->weight_count=l->weight_type?l->weight_count:0u;
 if(out->weight_count>8u||poe_ge_decode_weights(l,bytes,l->stride,0,out->weights,8u)!=POE_GE_VERTEX_OK)return 0;
 c->report->vertices_decoded++;return 1;
}
static void emit_indices(void*user,uint32_t a,uint32_t b,uint32_t d){
 DrawContext*c=(DrawContext*)user;PoeGePipelineVertex va,vb,vd;int ra,rb,rd;
 if(c->result!=POE_GE_PIPELINE_OK)return;
 ra=decode_one(c,a,&va);rb=decode_one(c,b,&vb);rd=decode_one(c,d,&vd);
 if(ra<0||rb<0||rd<0){c->result=POE_GE_PIPELINE_TRANSFORM_ERROR;return;}
 if(!ra||!rb||!rd){c->result=POE_GE_PIPELINE_MEMORY_FAULT;return;}
 c->emit(c->emit_user,&va,&vb,&vd);c->report->triangles_emitted++;
}
PoeGePipelineResult poe_ge_pipeline_draw(const PoeGeState*s,const PoeGumMatrix*m,
 const PoeGeViewport*v,PoeGeMemoryReadFn read,void*memory_user,PoeGePipelineTriangleFn emit,
 void*emit_user,PoeGePipelineReport*out){
 uint8_t*raw=0;uint16_t*indices=0;size_t bytes=0,count;uint32_t max_vertices;
 PoeGePrimitiveResult assembled;DrawContext context;PoeGePipelineResult result=POE_GE_PIPELINE_OK;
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
  emit_indices,&context,&out->triangles_emitted);
 free(indices);
 if(assembled!=POE_GE_PRIM_OK)result=POE_GE_PIPELINE_DECODE_ERROR;
 else result=context.result;
 return result;
}
