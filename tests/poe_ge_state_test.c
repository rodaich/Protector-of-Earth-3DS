#include "poe_ge_state.h"
#include <assert.h>
#include <stdint.h>
int main(void){
 PoeGeState s;PoeGeAddressState a;poe_ge_state_reset(&s);poe_ge_address_reset(&a);
 poe_ge_address_command(&a,0x10u,0x00080000u,0);
 assert(poe_ge_state_command(&s,&a,0x01u,0x00123456u)==POE_GE_STATE_OK);
 assert(s.has_vertex_address&&s.vertex_address==0x08123456u);
 poe_ge_address_command(&a,0x13u,0x00000100u,0);
 assert(poe_ge_state_command(&s,&a,0x02u,0x00000020u)==POE_GE_STATE_OK);
 assert(s.has_index_address&&s.index_address==0x08010020u);
 assert(poe_ge_state_command(&s,&a,0x12u,3u|(7u<<2)|(3u<<5)|(3u<<7))==POE_GE_STATE_OK);
 assert(s.has_vertex_type&&s.vertex_layout_valid&&s.vertex_layout.stride==36);
 assert(poe_ge_state_command(&s,&a,0x04u,4u|(4u<<16))==POE_GE_STATE_OK);
 assert(s.has_primitive&&s.primitive_count==4&&s.primitive_type==4);
 poe_ge_address_command(&a,0x13u,0x00FFFFFFu,0);
 assert(poe_ge_state_command(&s,&a,0x01u,0x100u)==POE_GE_STATE_BAD_ADDRESS);
 assert(poe_ge_state_command(&s,&a,0x42u,0x3F8000u)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0x43u,0x3F8000u)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0x44u,0x3F0000u)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0x45u,0x432000u)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0x46u,0x42F000u)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0x47u,0x3F0000u)==POE_GE_STATE_OK);
 assert(s.viewport_valid&&s.viewport_valid_mask==0x3Fu);
 assert(s.viewport.scale_x==1.0f&&s.viewport.scale_y==1.0f&&s.viewport.scale_z==0.5f);
 assert(s.viewport.offset_x==160.0f&&s.viewport.offset_y==120.0f&&s.viewport.offset_z==0.5f);
 assert(poe_ge_state_command(0,&a,0x01u,0)==POE_GE_STATE_INVALID_ARGUMENT);
 /* Matrix commands flow through the same GE state decoder. */
 assert(s.matrices.world.m[0]==1.0f);
 return 0;
}
