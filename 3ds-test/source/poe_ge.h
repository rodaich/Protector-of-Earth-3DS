#ifndef POE_GE_H
#define POE_GE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Bounded first-stage PSP GE command decoder. This audits words; it does not rasterize. */
typedef struct { uint32_t command_count, primitive_count, total_primitive_vertices; uint32_t opcode_count[256]; uint32_t last_vertex_type, last_vertex_address, last_index_address, last_primitive_type, last_primitive_vertices; uint32_t end_seen, finish_seen, control_flow_commands; } PoeGeAudit;
typedef enum { POE_GE_OK=0, POE_GE_INVALID_ARGUMENT=1, POE_GE_MISALIGNED_STREAM=2, POE_GE_COMMAND_LIMIT=3 } PoeGeResult;
PoeGeResult poe_ge_audit_words(const uint32_t *words,size_t word_count,size_t max_commands,PoeGeAudit *out);
#ifdef __cplusplus
}
#endif
#endif
