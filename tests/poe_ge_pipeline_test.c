#include "poe_ge_pipeline.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
typedef struct { uint8_t bytes[256];uint32_t base;unsigned emitted;float first_x; } Memory;
static int read_mem(void*u,uint32_t a,void*d,size_t n){Memory*m=u;if(a<m->base||n>sizeof(m->bytes)||(size_t)(a-m->base)>sizeof(m->bytes)-n)return 0;memcpy(d,m->bytes+(a-m->base),n);return 1;}
static void triangle(void*u,const PoeGePipelineVertex*a,const PoeGePipelineVertex*b,const PoeGePipelineVertex*c){Memory*m=u;(void)b;(void)c;m->emitted++;m->first_x=a->transformed.screen[0];}
int main(void){
 PoeGeState s;PoeGumMatrix m;PoeGeViewport v={100,100,0.5f,160,120,0.5f};PoeGePipelineReport r;Memory mem;float xyz[9]={-0.5f,-0.5f,0,0.5f,-0.5f,0,0,0.5f,0};
 memset(&mem,0,sizeof(mem));mem.base=0x1000;memcpy(mem.bytes,xyz,sizeof(xyz));
 poe_ge_state_reset(&s);s.vertex_address=0x1000;s.has_vertex_address=1;s.vertex_type=3u<<7;s.has_vertex_type=1;
 assert(poe_ge_vertex_layout(s.vertex_type,&s.vertex_layout)==POE_GE_VERTEX_OK);s.vertex_layout_valid=1;
 s.primitive_type=3;s.primitive_count=3;s.has_primitive=1;poe_gum_identity(&m);
 assert(poe_ge_pipeline_draw(&s,&m,&v,read_mem,&mem,triangle,&mem,&r)==POE_GE_PIPELINE_OK);
 assert(r.indices_decoded==3&&r.vertices_decoded==3&&r.triangles_emitted==1&&mem.emitted==1);
 assert(mem.first_x>109&&mem.first_x<111);
 /* A 16-bit index stream reorders the same triangle. */
 s.vertex_type=(3u<<7)|(2u<<11);assert(poe_ge_vertex_layout(s.vertex_type,&s.vertex_layout)==POE_GE_VERTEX_OK);
 s.index_address=0x1080;s.has_index_address=1;{uint8_t ix[6]={2,0,1,0,0,0};memcpy(mem.bytes+0x80,ix,6);}
 assert(poe_ge_pipeline_draw(&s,&m,&v,read_mem,&mem,triangle,&mem,&r)==POE_GE_PIPELINE_OK);
 assert(r.indices_decoded==3&&r.triangles_emitted==1);
 s.primitive_type=6;assert(poe_ge_pipeline_draw(&s,&m,&v,read_mem,&mem,triangle,&mem,&r)==POE_GE_PIPELINE_UNSUPPORTED_PRIMITIVE);
 s.primitive_type=3;s.vertex_address=0xFFFFFFF0u;assert(poe_ge_pipeline_draw(&s,&m,&v,read_mem,&mem,triangle,&mem,&r)==POE_GE_PIPELINE_MEMORY_FAULT);
 return 0;
}
