#include "poe_ge.h"
#include <string.h>
#define GE_VADDR 0x01u
#define GE_IADDR 0x02u
#define GE_PRIM 0x04u
#define GE_JUMP 0x08u
#define GE_BJUMP 0x09u
#define GE_CALL 0x0Au
#define GE_RET 0x0Bu
#define GE_END 0x0Cu
#define GE_FINISH 0x0Fu
#define GE_VTYPE 0x12u
PoeGeResult poe_ge_audit_words(const uint32_t *words,size_t count,size_t limit,PoeGeAudit *out) {
 size_t i; if(!out || (!words && count)) return POE_GE_INVALID_ARGUMENT; memset(out,0,sizeof(*out));
 if(count>limit) return POE_GE_COMMAND_LIMIT;
 for(i=0;i<count;i++){ uint32_t w=words[i],op=w>>24,p=w&0x00FFFFFFu; out->command_count++; out->opcode_count[op]++;
  switch(op){ case GE_VADDR: out->last_vertex_address=p; break; case GE_IADDR: out->last_index_address=p; break; case GE_VTYPE: out->last_vertex_type=p; break;
  case GE_PRIM: out->last_primitive_type=(p>>16)&7u; out->last_primitive_vertices=p&0xFFFFu; out->primitive_count++; out->total_primitive_vertices+=out->last_primitive_vertices; break;
  case GE_JUMP: case GE_BJUMP: case GE_CALL: case GE_RET: out->control_flow_commands++; break;
  case GE_END: out->end_seen=1; break; case GE_FINISH: out->finish_seen=1; break; default: break; }
 }
 return POE_GE_OK;
}
