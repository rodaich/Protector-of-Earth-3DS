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
 assert(poe_ge_state_command(&s,&a,0xD4u,12u|(34u<<10))==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0xD5u,400u|(250u<<10))==POE_GE_STATE_OK);
 assert(s.scissor_valid&&s.scissor_x1==12u&&s.scissor_y1==34u&&s.scissor_x2==400u&&s.scissor_y2==250u);
 assert(poe_ge_state_command(&s,&a,0xD6u,0x12345u)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0xD7u,0xABCDEu)==POE_GE_STATE_OK);
 assert(s.depth_range_valid&&s.near_z==0x2345u&&s.far_z==0xBCDEu);
 assert(poe_ge_state_command(&s,&a,0x23u,1u)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0xDEu,4u)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0xE7u,1u)==POE_GE_STATE_OK);
 assert(s.depth_test_enabled==1u&&s.depth_function==4u&&s.depth_write_disabled==1u);
 assert(poe_ge_state_command(&s,&a,0xC8u,0x00112233u)==POE_GE_STATE_OK);
 assert(s.has_texture_env_color&&s.texture_env_color==0x00112233u);
 poe_ge_address_reset(&a);
 assert(poe_ge_state_command(&s,&a,0xA0u,0x12345Fu)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0xA8u,0x120u)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0xB8u,0x305u)==POE_GE_STATE_OK);
 assert(s.texture_base[0]==0x123450u&&s.texture_buffer_width[0]==0x120u&&s.texture_size[0]==0x305u);
 assert(s.texture_base_valid==1u&&s.texture_width_valid==1u&&s.texture_size_valid==1u);
 assert(poe_ge_state_command(&s,&a,0xB0u,0x4567Fu)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0xB1u,0x100u)==POE_GE_STATE_OK);
 assert(poe_ge_state_command(&s,&a,0xC5u,0x00030204u)==POE_GE_STATE_OK);
 assert(s.has_clut_base&&s.clut_base==0x45670u&&s.has_clut_buffer_width&&s.has_clut_format);
 assert(s.clut_shift==1u&&s.clut_mask==2u&&s.clut_start==3u&&s.clut_csm==0u);
 assert(poe_ge_state_command(0,&a,0x01u,0)==POE_GE_STATE_INVALID_ARGUMENT);
 assert(s.matrices.world.m[0]==1.0f);
 return 0;
}
