#include "poe_ge.h"
#include <assert.h>
#include <stdint.h>
int main(void){ const uint32_t list[]={0x12000123u,0x01001234u,0x02005678u,0x04040002u,0x04020003u,0x0F000000u,0x0C000000u}; PoeGeAudit a;
 assert(poe_ge_audit_words(list,7,64,&a)==POE_GE_OK); assert(a.command_count==7); assert(a.primitive_count==2); assert(a.total_primitive_vertices==5); assert(a.last_vertex_type==0x123); assert(a.last_vertex_address==0x1234); assert(a.last_index_address==0x5678); assert(a.last_primitive_type==2); assert(a.last_primitive_vertices==3); assert(a.finish_seen&&a.end_seen); assert(a.opcode_count[4]==2);
 assert(poe_ge_audit_words(list,7,6,&a)==POE_GE_COMMAND_LIMIT); assert(poe_ge_audit_words(0,1,8,&a)==POE_GE_INVALID_ARGUMENT); assert(poe_ge_audit_words(0,0,8,&a)==POE_GE_OK); assert(a.command_count==0); return 0; }
