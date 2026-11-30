#include "poe_ge_exec.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>

typedef struct { uint32_t words[32]; uint32_t base; unsigned seen; } Memory;
static int read_word(void *u,uint32_t a,uint32_t *w){Memory*m=u;if(a<m->base||((a-m->base)&3u)||((a-m->base)/4u)>=32u)return 0;*w=m->words[(a-m->base)/4u];return 1;}
static int resolve(void *u,uint32_t op,uint32_t p,uint32_t *a){Memory*m=u;(void)op;if(p==0x00FFFFFFu)return 0;*a=m->base+p;return 1;}
static void observe(void*u,uint8_t op,uint32_t p,uint32_t pc){Memory*m=u;(void)op;(void)p;(void)pc;m->seen++;}
int main(void){
 Memory m; PoeGeExecConfig c; PoeGeExecReport r; memset(&m,0,sizeof(m));m.base=0x1000;
 /* CALL 0x1010; END; subroutine: ordinary command; RET */
 m.words[0]=0x0A000010u;m.words[1]=0x0C000000u;m.words[4]=0x13000001u;m.words[5]=0x0B000000u;
 memset(&c,0,sizeof(c));c.read_word=read_word;c.resolve_target=resolve;c.on_command=observe;c.user=&m;c.start_address=0x1000;c.max_commands=16;c.max_call_depth=2;
 assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_OK);assert(r.ended&&r.calls==1&&r.returns==1&&r.commands_executed==4);assert(m.seen==4);
 c.start_address=0x1004;c.max_commands=1;assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_OK);
 c.start_address=0x1000;c.max_commands=1;assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_COMMAND_LIMIT);
 m.words[0]=0x0B000000u;c.start_address=0x1000;assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_STACK_UNDERFLOW);
 m.words[0]=0x08000005u;c.max_commands=16;assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_OK);assert(r.jumps==1&&r.ended);\n m.words[0]=0x08FFFFFFu;assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_BAD_TARGET);
 m.words[0]=0x09000000u;assert(poe_ge_execute_display_list(&c,&r)==POE_GE_EXEC_UNSUPPORTED_FLOW);
 return 0;
}
