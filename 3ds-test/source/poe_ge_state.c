#include "poe_ge_state.h"
#include "poe_ge_float.h"
#include "poe_ge_matrix.h"
#include <string.h>
void poe_ge_state_reset(PoeGeState*s){if(!s)return;memset(s,0,sizeof(*s));poe_ge_matrix_reset(&s->matrices);}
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
 case 0x42u:s->viewport.scale_x=poe_ge_float24_to_float(p);s->viewport_valid_mask|=1u;break;
 case 0x43u:s->viewport.scale_y=poe_ge_float24_to_float(p);s->viewport_valid_mask|=2u;break;
 case 0x44u:s->viewport.scale_z=poe_ge_float24_to_float(p);s->viewport_valid_mask|=4u;break;
 case 0x45u:s->viewport.offset_x=poe_ge_float24_to_float(p);s->viewport_valid_mask|=8u;break;
 case 0x46u:s->viewport.offset_y=poe_ge_float24_to_float(p);s->viewport_valid_mask|=16u;break;
 case 0x47u:s->viewport.offset_z=poe_ge_float24_to_float(p);s->viewport_valid_mask|=32u;break;
 default:(void)poe_ge_matrix_command(&s->matrices,op,p);break;
 }
 s->viewport_valid=(s->viewport_valid_mask==0x3Fu);
 return POE_GE_STATE_OK;
}
