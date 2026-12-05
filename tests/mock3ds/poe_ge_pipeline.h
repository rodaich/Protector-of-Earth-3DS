#ifndef MOCK_POE_GE_PIPELINE_H
#define MOCK_POE_GE_PIPELINE_H
#include <stdint.h>
#include "poe_psp_gum.h"
typedef struct { struct { float ndc[3]; float screen[3]; } transformed;
                 struct { float u, v; } texcoord;
                 struct { uint8_t r, g, b, a; } color; } PoeGePipelineVertex;
#endif
