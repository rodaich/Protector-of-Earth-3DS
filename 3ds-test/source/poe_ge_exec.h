#ifndef POE_GE_EXEC_H
#define POE_GE_EXEC_H
#include <stddef.h>
#include <stdint.h>
#include "poe_ge_address.h"
#include "poe_ge_state.h"
#include "poe_ge_pipeline.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef int (*PoeGeReadWordFn)(void *user,uint32_t address,uint32_t *word);
typedef int (*PoeGeResolveTargetFn)(void *user,uint32_t opcode,uint32_t payload,uint32_t *address);
typedef void (*PoeGeCommandFn)(void *user,uint8_t opcode,uint32_t payload,uint32_t command_address);
typedef int (*PoeGeBoundingBoxFn)(void *user,uint32_t payload,uint32_t command_address);
typedef enum { POE_GE_EVENT_SIGNAL=1,POE_GE_EVENT_FINISH=2 } PoeGeEventType;
typedef void (*PoeGeEventFn)(void *user,PoeGeEventType type,uint32_t payload);
typedef struct {
 PoeGeReadWordFn read_word;
 PoeGeResolveTargetFn resolve_target;
 PoeGeAddressState *address_state;
 PoeGeState *ge_state;
 PoeGeBoundingBoxFn test_bounding_box;
 PoeGeEventFn on_event;
 PoeGeMemoryReadFn read_memory;
 PoeGePipelineTriangleFn on_triangle;
 void *pipeline_user; /* legacy shared callback context */
 void *memory_user;
 void *triangle_user;
 PoeGeCommandFn on_command;
 void *user;
 void *command_user;
 uint32_t start_address;
 size_t max_commands,max_call_depth;
} PoeGeExecConfig;
typedef struct {
 size_t commands_executed,calls,jumps,returns,signals,finishes;
 uint32_t final_pc,ended;
 PoeGePipelineReport pipeline;
} PoeGeExecReport;
typedef enum {
 POE_GE_EXEC_OK=0,POE_GE_EXEC_INVALID_ARGUMENT=1,POE_GE_EXEC_READ_FAULT=2,
 POE_GE_EXEC_BAD_TARGET=3,POE_GE_EXEC_STACK_OVERFLOW=4,POE_GE_EXEC_STACK_UNDERFLOW=5,
 POE_GE_EXEC_COMMAND_LIMIT=6,POE_GE_EXEC_UNSUPPORTED_FLOW=7,POE_GE_EXEC_PIPELINE_ERROR=8
} PoeGeExecResult;
PoeGeExecResult poe_ge_execute_display_list(const PoeGeExecConfig *config,PoeGeExecReport *report);
#ifdef __cplusplus
}
#endif
#endif
