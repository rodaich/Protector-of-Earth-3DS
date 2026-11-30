#include "poe_ge_address.h"
#include <assert.h>
#include <stdint.h>
int main(void){
 PoeGeAddressState s;uint32_t a=0;
 poe_ge_address_reset(&s);
 assert(poe_ge_resolve_address(&s,0x00123456u,&a)&&a==0x00123456u);
 poe_ge_address_command(&s,0x10u,0x00080000u,0x1000u);
 assert(poe_ge_resolve_address(&s,0x00123456u,&a)&&a==0x08123456u);
 poe_ge_address_command(&s,0x13u,0x00000123u,0);
 assert(poe_ge_resolve_address(&s,0x00000045u,&a)&&a==0x08112345u);
 poe_ge_address_command(&s,0x10u,0,0);
 poe_ge_address_command(&s,0x14u,0,0x08801000u);
 assert(poe_ge_resolve_address(&s,0x00000020u,&a)&&a==0x08801020u);
 poe_ge_address_command(&s,0x13u,0x00FFFFFFu,0);\n assert(!poe_ge_resolve_address(&s,0x00000100u,&a));
 poe_ge_address_reset(&s);assert(!poe_ge_resolve_address(0,0,&a));
 return 0;
}
