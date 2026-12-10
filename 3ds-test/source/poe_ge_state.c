#include "poe_ge_state.h"
#include "poe_ge_float.h"
#include "poe_ge_matrix.h"
#include <string.h>
void poe_ge_state_reset(PoeGeState*s){if(!s)return;memset(s,0,sizeof(*s));poe_ge_matrix_reset(&s->matrices);s->morph_weights[0]=1.0f;s->clut_mask=0xFFu;s->depth_function=7u;}
PoeGeStateResult poe_ge_state_command(PoeGeState*s,const PoeGeAddressState*a,uint8_t op,uint32_t p){
 uint32_t address;unsigned level;
 if(!s)return POE_GE_STATE_INVALID_ARGUMENT;
 switch(op){
 case 0x01u:if(!poe_ge_resolve_address(a,p,&address))return POE_GE_STATE_BAD_ADDRESS;s->vertex_address=address;s->has_vertex_address=1;break;
 case 0x02u:if(!poe_ge_resolve_address(a,p,&address))return POE_GE_STATE_BAD_ADDRESS;s->index_address=address;s->has_index_address=1;break;
 case 0x04u:s->primitive_count=p&0xFFFFu;s->primitive_type=(p>>16)&7u;s->has_primitive=1;break;
 case 0x12u:s->vertex_type=p;s->has_vertex_type=1;s->vertex_layout_valid=(poe_ge_vertex_layout(p,&s->vertex_layout)==POE_GE_VERTEX_OK);break;
 case 0x2Cu:case 0x2Du:case 0x2Eu:case 0x2Fu:case 0x30u:case 0x31u:case 0x32u:case 0x33u:
  level=(unsigned)(op-0x2Cu);s->morph_weights[level]=poe_ge_float24_to_float(p);s->morph_weight_valid_mask|=(uint8_t)(1u<<level);break;
 case 0x42u:s->viewport.scale_x=poe_ge_float24_to_float(p);s->viewport_valid_mask|=1u;break;
 case 0x43u:s->viewport.scale_y=poe_ge_float24_to_float(p);s->viewport_valid_mask|=2u;break;
 case 0x44u:s->viewport.scale_z=poe_ge_float24_to_float(p);s->viewport_valid_mask|=4u;break;
 case 0x45u:s->viewport.offset_x=poe_ge_float24_to_float(p);s->viewport_valid_mask|=8u;break;
 case 0x46u:s->viewport.offset_y=poe_ge_float24_to_float(p);s->viewport_valid_mask|=16u;break;
 case 0x47u:s->viewport.offset_z=poe_ge_float24_to_float(p);s->viewport_valid_mask|=32u;break;
 case 0xA0u:case 0xA1u:case 0xA2u:case 0xA3u:case 0xA4u:case 0xA5u:case 0xA6u:case 0xA7u:
  level=(unsigned)(op-0xA0u);if(!poe_ge_resolve_address(a,p,&address))return POE_GE_STATE_BAD_ADDRESS;s->texture_base[level]=address&0xFFFFFFF0u;s->texture_base_valid|=(uint8_t)(1u<<level);break;
 case 0xA8u:case 0xA9u:case 0xAAu:case 0xABu:case 0xACu:case 0xADu:case 0xAEu:case 0xAFu:
  level=(unsigned)(op-0xA8u);s->texture_buffer_width[level]=p;s->texture_width_valid|=(uint8_t)(1u<<level);break;
 case 0xB0u:if(!poe_ge_resolve_address(a,p,&address))return POE_GE_STATE_BAD_ADDRESS;s->clut_base=address&0xFFFFFFF0u;s->has_clut_base=1;break;
 case 0xB1u:s->clut_buffer_width=p;s->has_clut_buffer_width=1;break;
 case 0xB8u:case 0xB9u:case 0xBAu:case 0xBBu:case 0xBCu:case 0xBDu:case 0xBEu:case 0xBFu:
  level=(unsigned)(op-0xB8u);s->texture_size[level]=p;s->texture_size_valid|=(uint8_t)(1u<<level);break;
 case 0xC0u:s->texture_map_mode=p;s->has_texture_map_mode=1;break;
 case 0xC3u:s->texture_pixel_format=p;s->has_texture_pixel_format=1;break;
 case 0xC4u:s->clut_load=p;s->has_clut_load=1;break;
 case 0xC5u:s->clut_format=p;s->clut_shift=(uint8_t)((p>>2)&31u);s->clut_csm=(uint8_t)((p>>7)&1u);s->clut_mask=(uint8_t)((p>>8)&255u);s->clut_start=(uint8_t)((p>>16)&31u);s->has_clut_format=1;break;
 case 0xC6u:s->texture_filter=p;s->has_texture_filter=1;break;
 case 0xC7u:s->texture_wrap=p;s->has_texture_wrap=1;break;
 case 0xC8u:s->texture_env_color=p&0x00FFFFFFu;s->has_texture_env_color=1;break;
 case 0xC9u:s->texture_function=p;s->has_texture_function=1;break;
 case 0x21u:s->alpha_blend_enabled=(uint8_t)(p&1u);break;
 case 0x22u:s->alpha_test_enabled=(uint8_t)(p&1u);break;
 case 0xDBu:s->alpha_test_function=(uint8_t)(p&7u);s->alpha_test_reference=(uint8_t)((p>>8)&255u);s->alpha_test_mask=(uint8_t)((p>>16)&255u);break;
 case 0xDFu:s->blend_source_factor=(uint8_t)(p&15u);s->blend_destination_factor=(uint8_t)((p>>4)&15u);s->blend_equation=(uint8_t)((p>>8)&7u);break;
 case 0x23u:s->depth_test_enabled=(uint8_t)(p&1u);break;
 case 0xDEu:s->depth_function=(uint8_t)(p&7u);break;
 case 0xE7u:s->depth_write_disabled=(uint8_t)(p&1u);break;
 case 0xD3u:s->clear_mode=(uint8_t)(p&1u);s->clear_mask=(uint8_t)((p>>8)&7u);break;
 case 0xD4u:s->scissor_x1=(uint16_t)(p&0x3FFu);s->scissor_y1=(uint16_t)((p>>10)&0x3FFu);s->scissor_valid_mask|=1u;break;
 case 0xD5u:s->scissor_x2=(uint16_t)(p&0x3FFu);s->scissor_y2=(uint16_t)((p>>10)&0x3FFu);s->scissor_valid_mask|=2u;break;
 case 0xD6u:s->near_z=(uint16_t)(p&0xFFFFu);s->depth_range_valid_mask|=1u;break;
 case 0xD7u:s->far_z=(uint16_t)(p&0xFFFFu);s->depth_range_valid_mask|=2u;break;
 default:(void)poe_ge_matrix_command(&s->matrices,op,p);break;
 }
 s->viewport_valid=(s->viewport_valid_mask==0x3Fu);
 s->scissor_valid=(s->scissor_valid_mask==0x03u);
 s->depth_range_valid=(s->depth_range_valid_mask==0x03u);
 return POE_GE_STATE_OK;
}
