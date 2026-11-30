#ifndef POE_GE_EXEC_H
#define POE_GE_EXEC_H
#include <stddef.h>
#include <stdint.h>
#include "poe_ge_address.h"
#include "poe_ge_state.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef int (*PoeGeReadWordFn)(void *user, uint32_t address, uint32_t *word);
typedef int (*PoeGeResolveTargetFn)(void *user, uint32_t opcode, uint32_t payload, uint32_t *address);
typedef void (*PoeGeCommandFn)(void *user, uint8_t opcode, uint32_t payload, uint32_t command_address);
typedef int (*PoeGeBoundingBoxFn)(void *user, uint32_t payload, uint32_t command_address); /* 1 visible, 0 outside, -1 unavailable */\ntypedef enum { POE_GE_EVENT_SIGNAL=1, POE_GE_EVENT_FINISH=2 } PoeGeEventType;\ntypedef void (*PoeGeEventFn)(void *user,PoeGeEventType type,uint32_t payload);

typedef struct {
    PoeGeReadWordFn read_word;
    PoeGeResolveTargetFn resolve_target; /* optional when address_state is supplied */
    PoeGeAddressState *address_state;
    PoeGeState *ge_state; /* auto-updated for VADDR/IADDR/VTYPE/PRIM */
    PoeGeBoundingBoxFn test_bounding_box;
    PoeGeCommandFn on_command;
    void *user;
    uint32_t start_address;
    size_t max_commands;
    size_t max_call_depth;
} PoeGeExecConfig;

typedef struct {
    size_t commands_executed;
    size_t calls;
    size_t jumps;
    size_t returns;
    uint32_t final_pc;
    uint32_t ended;\n    size_t signals, finishes;
} PoeGeExecReport;

typedef enum {
    POE_GE_EXEC_OK = 0,
    POE_GE_EXEC_INVALID_ARGUMENT = 1,
    POE_GE_EXEC_READ_FAULT = 2,
    POE_GE_EXEC_BAD_TARGET = 3,
    POE_GE_EXEC_STACK_OVERFLOW = 4,
    POE_GE_EXEC_STACK_UNDERFLOW = 5,
    POE_GE_EXEC_COMMAND_LIMIT = 6,
    POE_GE_EXEC_UNSUPPORTED_FLOW = 7
} PoeGeExecResult;

/* Executes a bounded GE display list. Address translation is deliberately
 * delegated to the caller so PSP BASE/OFFSET and emulated memory are honored. */
PoeGeExecResult poe_ge_execute_display_list(const PoeGeExecConfig *config,
                                             PoeGeExecReport *report);
#ifdef __cplusplus
}
#endif
#endif
