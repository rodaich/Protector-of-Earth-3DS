#include "poe_ge_pipeline.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "CHECK failed line %d: %s\n", __LINE__, #x); return 1; } } while (0)
#include <stdint.h>
#include <string.h>
typedef struct { uint8_t bytes[256];uint32_t base;unsigned emitted;float first_x; } Memory;
static int read_mem(void*u,uint32_t a,void*d,size_t n){Memory*m=u;if(a<m->base||n>sizeof(m->bytes)||(size_t)(a-m->base)>sizeof(m->bytes)-n)return 0;memcpy(d,m->bytes+(a-m->base),n);return 1;}
static void triangle(void*u,const PoeGePipelineVertex*a,const PoeGePipelineVertex*b,const PoeGePipelineVertex*c){Memory*m=u;(void)b;(void)c;m->emitted++;m->first_x=a->transformed.screen[0];}
int main(void){
 PoeGeState s;PoeGumMatrix m;PoeGeViewport v={100,100,0.5f,160,120,0.5f};PoeGePipelineReport r;Memory mem;
 float xyz[9]={-0.5f,-0.5f,0,0.5f,-0.5f,0,0,0.5f,0};
 memset(&mem,0,sizeof(mem));mem.base=0x1000;memcpy(mem.bytes,xyz,sizeof(xyz));
 poe_ge_state_reset(&s);s.vertex_address=0x1000;s.has_vertex_address=1;s.vertex_type=3u<<7;s.has_vertex_type=1;
 CHECK(poe_ge_vertex_layout(s.vertex_type,&s.vertex_layout)==POE_GE_VERTEX_OK);s.vertex_layout_valid=1;
 s.primitive_type=3;s.primitive_count=3;s.has_primitive=1;poe_gum_identity(&m);
 CHECK(poe_ge_pipeline_draw(&s,&m,&v,read_mem,&mem,triangle,&mem,&r)==POE_GE_PIPELINE_OK);
 CHECK(r.indices_decoded==3&&r.vertices_decoded==3&&r.triangles_processed==1&&r.triangles_emitted==1&&mem.emitted==1);
 CHECK(mem.first_x>109&&mem.first_x<111);
 /* Unsigned 8-bit weights are divided by 128 and blend the first two bones. */
 { uint8_t skinned[42]; const float positions[9]={-0.5f,-0.5f,0,0.5f,-0.5f,0,0,0.5f,0};
   for(int i=0;i<3;i++){skinned[i*14]=64;skinned[i*14+1]=64;memcpy(skinned+i*14+2,&positions[i*3],3*sizeof(float));}
   memcpy(mem.bytes,skinned,sizeof(skinned));s.vertex_type=(3u<<7)|(1u<<9)|(1u<<14);
   CHECK(poe_ge_vertex_layout(s.vertex_type,&s.vertex_layout)==POE_GE_VERTEX_OK);s.vertex_layout_valid=1;
   poe_ge_state_reset(&s);s.vertex_address=0x1000;s.has_vertex_address=1;s.vertex_type=(3u<<7)|(1u<<9)|(1u<<14);s.has_vertex_type=1;
   CHECK(poe_ge_vertex_layout(s.vertex_type,&s.vertex_layout)==POE_GE_VERTEX_OK);s.vertex_layout_valid=1;
   s.primitive_type=3;s.primitive_count=3;s.has_primitive=1;poe_gum_identity(&m);
   s.matrices.bones[0].m[12]=0.2f;s.matrices.bones[1].m[12]=0.4f;mem.emitted=0;
   CHECK(poe_ge_pipeline_draw(&s,&m,&v,read_mem,&mem,triangle,&mem,&r)==POE_GE_PIPELINE_OK);
   CHECK(r.vertices_decoded==3&&r.triangles_emitted==1&&mem.emitted==1);
   CHECK(mem.first_x>139.0f&&mem.first_x<141.0f);
 }
 memcpy(mem.bytes,xyz,sizeof(xyz));
 /* A 16-bit index stream reorders the same triangle. */
 s.vertex_type=(3u<<7)|(2u<<11);CHECK(poe_ge_vertex_layout(s.vertex_type,&s.vertex_layout)==POE_GE_VERTEX_OK);
 s.index_address=0x1080;s.has_index_address=1;{uint8_t ix[6]={2,0,1,0,0,0};memcpy(mem.bytes+0x80,ix,6);}
 mem.emitted=0;
 CHECK(poe_ge_pipeline_draw(&s,&m,&v,read_mem,&mem,triangle,&mem,&r)==POE_GE_PIPELINE_OK);
 CHECK(r.indices_decoded==3&&r.triangles_processed==1&&r.triangles_emitted==1&&mem.emitted==1);
 /* One vertex outside the left clip plane becomes a two-triangle quad. */
 s.vertex_type=3u<<7;CHECK(poe_ge_vertex_layout(s.vertex_type,&s.vertex_layout)==POE_GE_VERTEX_OK);
 {float clip_xyz[9]={-2,-0.5f,0,0.5f,-0.5f,0,0,0.5f,0};memcpy(mem.bytes,clip_xyz,sizeof(clip_xyz));}
 mem.emitted=0;
 CHECK(poe_ge_pipeline_draw(&s,&m,&v,read_mem,&mem,triangle,&mem,&r)==POE_GE_PIPELINE_OK);
 CHECK(r.triangles_processed==1&&r.triangles_clipped==1&&r.triangles_emitted==2&&r.triangles_discarded==0&&mem.emitted==2);
 /* A triangle wholly outside the right plane is discarded. */
 {float outside[9]={2,-0.5f,0,3,-0.5f,0,2.5f,0.5f,0};memcpy(mem.bytes,outside,sizeof(outside));}
 mem.emitted=0;
 CHECK(poe_ge_pipeline_draw(&s,&m,&v,read_mem,&mem,triangle,&mem,&r)==POE_GE_PIPELINE_OK);
 CHECK(r.triangles_processed==1&&r.triangles_clipped==1&&r.triangles_emitted==0&&r.triangles_discarded==1&&mem.emitted==0);
 s.primitive_type=6;CHECK(poe_ge_pipeline_draw(&s,&m,&v,read_mem,&mem,triangle,&mem,&r)==POE_GE_PIPELINE_UNSUPPORTED_PRIMITIVE);
 s.primitive_type=3;s.vertex_address=0xFFFFFFF0u;CHECK(poe_ge_pipeline_draw(&s,&m,&v,read_mem,&mem,triangle,&mem,&r)==POE_GE_PIPELINE_MEMORY_FAULT);
 return 0;
}
