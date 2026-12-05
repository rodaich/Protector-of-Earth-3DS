#include "poe_ge_exec.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
typedef struct {
 uint32_t words[32],base,signal_payload,finish_payload;
 uint8_t ram[128];
 unsigned seen,signals,finishes,triangles;
} Memory;
static int read_word(void*u,uint32_t a,uint32_t*w){
 Memory*m=u;if(a<m->base||((a-m->base)&3u)||((a-m->base)/4u)>=32u)return 0;
 *w=m->words[(a-m->base)/4u];return 1;
}
static int read_memory(void*u,uint32_t a,void*d,size_t n){
 Memory*m=u;if(a<0x2000u||n>sizeof(m->ram)||(size_t)(a-0x2000u)>sizeof(m->ram)-n)return 0;
 memcpy(d,m->ram+(a-0x2000u),n);return 1;
}
static void triangle(void*u,const PoeGePipelineVertex*a,const PoeGePipelineVertex*b,const PoeGePipelineVertex*c){
 Memory*m=u;(void)a;(void)b;(void)c;m->triangles++;
}
static void observe(void*u,uint8_t op,uint32_t p,uint32_t pc){Memory*m=u;(void)op;(void)p;(void)pc;m->seen++;}
static int test_bbox(void*u,uint32_t p,uint32_t pc){(void)u;(void)pc;return p==1u?1:0;}
static void event(void*u,PoeGeEventType t,uint32_t p){
 Memory*m=u;if(t==POE_GE_EVENT_SIGNAL){m->signals++;m->signal_payload=p;}
 else if(t==POE_GE_EVENT_FINISH){m->finishes++;m->finish_payload=p;}
}
int main(void){
 Memory m;PoeGeExecConfig c;PoeGeExecReport r;PoeGeAddressState address;PoeGeState ge;
 memset(&m,0,sizeof(m));m.base=0x1000;
 /* ORIGIN; CALL; subroutine changes OFFSET; RET restores it; VADDR; END. */
 m.words[0]=0x14000000u;m.words[1]=0x0A000010u;
 m.words[2]=0x01000020u;m.words[3]=0x0C000000u;
 m.words[4]=0x13000001u;m.words[5]=0x0B000000u;
 poe_ge_address_reset(&address);memset(&c,0,sizeof(c));
 c.read_word=read_word;c.address_state=&address;c.on_command=observe;c.user=&m;
 poe_ge_state_reset(&ge);c.ge_state=&ge;c.start_address=0x1000;c.max_commands=16;c.max_call_depth=2;
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_OK);
 assert(r.ended&&r.calls==1&&r.returns==1&&r.commands_executed==6&&m.seen==6);
 assert(ge.has_vertex_address&&ge.vertex_address==0x1020u);
 c.start_address=0x1008;c.max_commands=1;
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_COMMAND_LIMIT);
 c.start_address=0x1000;c.max_commands=1;poe_ge_address_reset(&address);
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_COMMAND_LIMIT);
 m.words[0]=0x0B000000u;poe_ge_address_reset(&address);
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_STACK_UNDERFLOW);
 /* JUMP ignores the low two target bits. */
 m.words[0]=0x14000000u;m.words[1]=0x0800000Bu;m.words[2]=0x0C000000u;
 c.max_commands=16;poe_ge_address_reset(&address);
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_OK);assert(r.jumps==1&&r.ended);
 /* OFFSET overflow is rejected. */
 m.words[0]=0x13FFFFFFu;m.words[1]=0x08000100u;poe_ge_address_reset(&address);
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_BAD_TARGET);
 /* BJUMP without a preceding valid BBOX is not guessed. */
 m.words[0]=0x09000000u;poe_ge_address_reset(&address);
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_UNSUPPORTED_FLOW);
 c.test_bounding_box=test_bbox;
 m.words[0]=0x14000000u;m.words[1]=0x07000000u;m.words[2]=0x09000010u;m.words[4]=0x0C000000u;
 poe_ge_address_reset(&address);
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_OK);assert(r.jumps==1&&r.ended);
 m.words[1]=0x07000001u;poe_ge_address_reset(&address);
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_OK);assert(r.jumps==0&&r.ended);
 /* SIGNAL/FINISH callbacks occur when END is reached. */
 m.words[0]=0x0E123456u;m.words[1]=0x0F654321u;m.words[2]=0x0C000000u;
 c.start_address=0x1000;c.on_event=event;poe_ge_address_reset(&address);
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_OK);
 assert(r.signals==1&&r.finishes==1&&m.signals==1&&m.finishes==1);
 assert(m.signal_payload==0x123456u&&m.finish_payload==0x654321u);
 /* The display-list executor forwards matrix commands into GE state. */
 memset(m.words,0,sizeof(m.words));
 m.words[0]=0x3A000000u;
 { static const uint32_t w[12]={0x400000u,0,0,0,0x3F8000u,0,0,0,0x3F8000u,0x404000u,0,0};
   for(unsigned i=0;i<12u;i++)m.words[1+i]=0x3B000000u|w[i]; }
 m.words[13]=0x0C000000u;poe_ge_address_reset(&address);poe_ge_state_reset(&ge);
 c.start_address=0x1000;c.max_commands=32;
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_OK&&r.ended);
 assert(ge.matrices.world.m[0]==2.0f&&ge.matrices.world.m[5]==1.0f&&ge.matrices.world.m[10]==1.0f);
 assert(ge.matrices.world.m[12]==3.0f&&ge.matrices.world.m[15]==1.0f);
 assert(ge.matrices.dirty==POE_GE_DIRTY_WORLD);
 /* PRIM triggers the CPU pipeline with the decoded viewport and MVP. */
 { float xyz[9]={-0.5f,-0.5f,0,0.5f,-0.5f,0,0,0.5f,0};
   memcpy(m.ram,xyz,sizeof(xyz));poe_ge_state_reset(&ge);
   ge.vertex_address=0x2000u;ge.has_vertex_address=1;ge.vertex_type=3u<<7;ge.has_vertex_type=1;
   assert(poe_ge_vertex_layout(ge.vertex_type,&ge.vertex_layout)==POE_GE_VERTEX_OK);ge.vertex_layout_valid=1;
   ge.viewport.scale_x=100;ge.viewport.scale_y=100;ge.viewport.scale_z=0.5f;
   ge.viewport.offset_x=160;ge.viewport.offset_y=120;ge.viewport.offset_z=0.5f;ge.viewport_valid_mask=0x3Fu;ge.viewport_valid=1;
   m.words[0]=0x04030003u;m.words[1]=0x0C000000u;poe_ge_address_reset(&address);
   c.read_memory=read_memory;c.on_triangle=triangle;c.pipeline_user=&m;c.max_commands=4;
   assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_OK);
   assert(m.triangles==1&&r.pipeline.triangles_emitted==1&&r.pipeline.vertices_decoded==3);
 }
 return 0;
}
