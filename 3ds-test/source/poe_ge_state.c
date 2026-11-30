#include "poe_ge_state.h"
#include <string.h>
void poe_ge_state_reset(PoeGeState*s){if(s)memset(s,0,sizeof(*s));}
PoeGeStateResult poe_ge_state_command(PoeGeState*s,const PoeGeAddressState*a,uint8_t op,uint32_t p){
 uint32_t address;
 if(!s)return POE_GE_STATE_INVALID_ARGUMENT;
 switch(op){
 case 0x01u:
  if(!poe_ge_resolve_address(a,p,&address))return POE_GE_STATE_BAD_ADDRESS;
  s->vertex_address=address;s->has_vertex_address=1;break;
 case 0x02u:
  if(!poe_ge_resolve_address(a,p,&address))return POE_GE_STATE_BAD_ADDRESS;
  s->index_address=address;s->has_index_address=1;break;
 case 0x04u:
  s->primitive_count=p&0xFFFFu;s->primitive_type=(p>>16)&7u;s->has_primitive=1;break;
 case 0x12u:
  s->vertex_type=p;s->has_vertex_type=1;
  s->vertex_layout_valid=(poe_ge_vertex_layout(p,&s->vertex_layout)==POE_GE_VERTEX_OK);break;
 default:break;
 }
 return POE_GE_STATE_OK;
}
