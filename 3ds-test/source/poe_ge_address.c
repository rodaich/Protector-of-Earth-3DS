#include "poe_ge_address.h"
#include <stddef.h>
void poe_ge_address_reset(PoeGeAddressState*s){if(s){s->base=0;s->offset=0;}}
void poe_ge_address_command(PoeGeAddressState*s,uint8_t op,uint32_t p,uint32_t pc){
 if(!s)return;
 if(op==0x10u)s->base=((p>>16)&0x0Fu)<<24;
 else if(op==0x13u)s->offset=(p&0x00FFFFFFu)<<8;
 else if(op==0x14u)s->offset=pc;
}
int poe_ge_resolve_address(const PoeGeAddressState*s,uint32_t operand,uint32_t*out){
 uint64_t value;
 if(!s||!out)return 0;
 value=(uint64_t)(s->base|(operand&0x00FFFFFFu))+(uint64_t)s->offset;
 if(value>0xFFFFFFFFull)return 0;
 *out=(uint32_t)value;return 1;
}
