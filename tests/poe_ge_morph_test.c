#include "poe_ge_morph.h"
#include <assert.h>
int main(void){const float targets[6]={1,2,3,4,5,6},weights[2]={0.25f,0.75f};float out[3];
 assert(poe_ge_morph_blend(targets,2,3,weights,out));assert(out[0]>3.24f&&out[0]<3.26f);assert(out[1]>4.24f&&out[1]<4.26f);assert(out[2]>5.24f&&out[2]<5.26f);
 return 0;}
