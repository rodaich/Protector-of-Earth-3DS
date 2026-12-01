#include "poe_ge_exec.h"
#include "poe_ge_matrix.h"
#include <stdlib.h>
#include <string.h>
#define GE_BBOX 0x07u
#define GE_JUMP 0x08u
#define GE_BJUMP 0x09u
#define GE_CALL 0x0Au
#define GE_RET 0x0Bu
#define GE_END 0x0Cu
#define GE_SIGNAL 0x0Eu
#define GE_FINISH 0x0Fu
#define GE_BASE 0x10u
#define GE_OFFSET 0x13u
#define GE_ORIGIN 0x14u
typedef struct { uint32_t return_pc,offset; } PoeGeCallFrame;
static int resolve_target(const PoeGeExecConfig *cfg,uint8_t opcode,uint32_t payload,uint32_t *target){
 int ok=cfg->address_state?poe_ge_resolve_address(cfg->address_state,payload,target):
  cfg->resolve_target(cfg->user,opcode,payload,target);
 if(ok)*target&=~3u;
 return ok;
}
PoeGeExecResult poe_ge_execute_display_list(const PoeGeExecConfig *cfg,PoeGeExecReport *out){
 PoeGeCallFrame *stack;size_t depth=0;uint32_t pc;
 int bbox_known=0,bbox_failed=0,signal_pending=0,finish_pending=0;
 uint32_t signal_payload=0,finish_payload=0;PoeGeExecResult result=POE_GE_EXEC_OK;
 if(!cfg||!out||!cfg->read_word||(!cfg->resolve_target&&!cfg->address_state)||
    (cfg->ge_state&&!cfg->address_state)||((cfg->read_memory==NULL)!=(cfg->on_triangle==NULL))||
    ((cfg->read_memory||cfg->on_triangle)&&!cfg->ge_state)||cfg->max_commands==0u||
    cfg->max_call_depth==0u||cfg->max_call_depth>2u)return POE_GE_EXEC_INVALID_ARGUMENT;
 memset(out,0,sizeof(*out));
 stack=(PoeGeCallFrame*)calloc(cfg->max_call_depth,sizeof(*stack));
 if(!stack)return POE_GE_EXEC_INVALID_ARGUMENT;
 pc=cfg->start_address;
 while(out->commands_executed<cfg->max_commands){
  uint32_t word=0,payload,target=0;uint8_t opcode;
  if((pc&3u)!=0u||!cfg->read_word(cfg->user,pc,&word)){result=POE_GE_EXEC_READ_FAULT;break;}
  if(pc>UINT32_MAX-4u){result=POE_GE_EXEC_READ_FAULT;break;}
  opcode=(uint8_t)(word>>24);payload=word&0x00FFFFFFu;out->commands_executed++;
  if(cfg->address_state&&(opcode==GE_BASE||opcode==GE_OFFSET||opcode==GE_ORIGIN))
   poe_ge_address_command(cfg->address_state,opcode,payload,pc);
  if(cfg->ge_state&&poe_ge_state_command(cfg->ge_state,cfg->address_state,opcode,payload)!=POE_GE_STATE_OK){
   result=POE_GE_EXEC_BAD_TARGET;goto done;
  }
  if(cfg->on_command)cfg->on_command(cfg->command_user?cfg->command_user:cfg->user,opcode,payload,pc);
  pc+=4u;
  switch(opcode){
   case 0x04u:
    if(cfg->on_triangle&&cfg->ge_state->primitive_count>=3u&&
       cfg->ge_state->primitive_type>=3u&&cfg->ge_state->primitive_type<=5u){
     PoeGumMatrix mvp;PoeGePipelineReport current;
     void *mu=cfg->memory_user?cfg->memory_user:(cfg->pipeline_user?cfg->pipeline_user:cfg->user);
     void *tu=cfg->triangle_user?cfg->triangle_user:(cfg->pipeline_user?cfg->pipeline_user:cfg->user);
     if(!cfg->ge_state->viewport_valid){result=POE_GE_EXEC_PIPELINE_ERROR;goto done;}
     poe_ge_matrix_mvp(&cfg->ge_state->matrices,&mvp);
     if(poe_ge_pipeline_draw(cfg->ge_state,&mvp,&cfg->ge_state->viewport,
        cfg->read_memory,mu,cfg->on_triangle,tu,&current)!=POE_GE_PIPELINE_OK){
      result=POE_GE_EXEC_PIPELINE_ERROR;goto done;
     }
     out->pipeline.indices_decoded+=current.indices_decoded;
     out->pipeline.vertices_decoded+=current.vertices_decoded;
     out->pipeline.triangles_processed+=current.triangles_processed;
     out->pipeline.triangles_emitted+=current.triangles_emitted;
     out->pipeline.triangles_clipped+=current.triangles_clipped;
     out->pipeline.triangles_discarded+=current.triangles_discarded;
    }
    break;
   case GE_BBOX:
    if(!cfg->test_bounding_box){bbox_known=0;break;}
    {int visible=cfg->test_bounding_box(cfg->user,payload,pc-4u);
     if(visible<0){bbox_known=0;break;}bbox_known=1;bbox_failed=(visible==0);}
    break;
   case GE_JUMP:case GE_CALL:case GE_BJUMP:
    if(opcode==GE_BJUMP){
     if(!bbox_known){result=POE_GE_EXEC_UNSUPPORTED_FLOW;goto done;}
     if(!bbox_failed)break;
    }
    if(!resolve_target(cfg,opcode,payload,&target)){result=POE_GE_EXEC_BAD_TARGET;goto done;}
    if(opcode==GE_CALL){
     /* The PSP GE has two return slots; deeper CALLs are ignored. */
     if(depth>=cfg->max_call_depth)break;
     stack[depth].return_pc=pc;
     stack[depth].offset=cfg->address_state?cfg->address_state->offset:0u;
     depth++;out->calls++;
    }else out->jumps++;
    pc=target;break;
   case GE_RET:
    if(depth==0u){result=POE_GE_EXEC_STACK_UNDERFLOW;goto done;}
    depth--;pc=stack[depth].return_pc;
    if(cfg->address_state)cfg->address_state->offset=stack[depth].offset;
    out->returns++;break;
   case GE_SIGNAL:signal_pending=1;signal_payload=payload;break;
   case GE_FINISH:finish_pending=1;finish_payload=payload;break;
   case GE_END:
    if(signal_pending){if(cfg->on_event)cfg->on_event(cfg->user,POE_GE_EVENT_SIGNAL,signal_payload);out->signals++;signal_pending=0;}
    if(finish_pending){if(cfg->on_event)cfg->on_event(cfg->user,POE_GE_EVENT_FINISH,finish_payload);out->finishes++;finish_pending=0;}
    out->ended=1u;goto done;
   default:break;
  }
 }
 if(result==POE_GE_EXEC_OK&&!out->ended)result=POE_GE_EXEC_COMMAND_LIMIT;
done:
 out->final_pc=pc;free(stack);return result;
}
