#ifndef POE_GE_ADDRESS_H
#define POE_GE_ADDRESS_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct { uint32_t base,offset; } PoeGeAddressState;
void poe_ge_address_reset(PoeGeAddressState *state);
void poe_ge_address_command(PoeGeAddressState *state,uint8_t opcode,uint32_t payload,uint32_t command_address);
/* Resolves ((BASE << 24) | operand) + OFFSET, rejecting 32-bit overflow. */
int poe_ge_resolve_address(const PoeGeAddressState *state,uint32_t operand,uint32_t *address);
#ifdef __cplusplus
}
#endif
#endif
