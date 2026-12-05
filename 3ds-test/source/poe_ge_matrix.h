#ifndef POE_GE_MATRIX_H
#define POE_GE_MATRIX_H
#include <stdint.h>
#include "poe_psp_gum.h"
#ifdef __cplusplus
extern "C" {
#endif
#define POE_GE_CMD_BONEMATRIXNUMBER 0x2Au
#define POE_GE_CMD_BONEMATRIXDATA 0x2Bu
#define POE_GE_CMD_WORLDMATRIXNUMBER 0x3Au
#define POE_GE_CMD_WORLDMATRIXDATA 0x3Bu
#define POE_GE_CMD_VIEWMATRIXNUMBER 0x3Cu
#define POE_GE_CMD_VIEWMATRIXDATA 0x3Du
#define POE_GE_CMD_PROJMATRIXNUMBER 0x3Eu
#define POE_GE_CMD_PROJMATRIXDATA 0x3Fu
#define POE_GE_CMD_TGENMATRIXNUMBER 0x40u
#define POE_GE_CMD_TGENMATRIXDATA 0x41u
#define POE_GE_BONE_COUNT 8u
#define POE_GE_BONE_WORDS 12u
#define POE_GE_BONE_TOTAL_WORDS (POE_GE_BONE_COUNT * POE_GE_BONE_WORDS)
#define POE_GE_DIRTY_WORLD 1u
#define POE_GE_DIRTY_VIEW 2u
#define POE_GE_DIRTY_PROJ 4u
#define POE_GE_DIRTY_TGEN 8u
#define POE_GE_DIRTY_BONES 16u
typedef struct {
 PoeGumMatrix world, view, proj, texgen;
 PoeGumMatrix bones[POE_GE_BONE_COUNT];
 uint32_t world_idx, view_idx, proj_idx, texgen_idx, bone_idx;
 uint32_t dirty, overflow_words;
} PoeGeMatrixState;
void poe_ge_matrix_reset(PoeGeMatrixState *s);
int poe_ge_matrix_command(PoeGeMatrixState *s,uint32_t cmd,uint32_t param);
void poe_ge_matrix_mvp(const PoeGeMatrixState *s,PoeGumMatrix *out);
uint32_t poe_ge_matrix_take_dirty(PoeGeMatrixState *s);
#ifdef __cplusplus
}
#endif
#endif
