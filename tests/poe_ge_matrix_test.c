#include "poe_ge_matrix.h"
#include "poe_ge_float.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
static int nearf(float a,float b){return fabsf(a-b)<1.0e-5f;}
static uint32_t f24(float f){uint32_t u;memcpy(&u,&f,4);return u>>8;}
int main(void){
 PoeGeMatrixState s;poe_ge_matrix_reset(&s);
 const float w[12]={2,0,0,0,3,0,0,0,4,5,6,7};
 poe_ge_matrix_command(&s,POE_GE_CMD_WORLDMATRIXNUMBER,0);
 for(int i=0;i<12;i++)poe_ge_matrix_command(&s,POE_GE_CMD_WORLDMATRIXDATA,f24(w[i]));
 float p[3]={1,1,1},o[4];poe_gum_transform_point(&s.world,p,o);
 CHECK(nearf(o[0],7)&&nearf(o[1],9)&&nearf(o[2],11)&&nearf(o[3],1));
 CHECK(poe_ge_matrix_take_dirty(&s)==POE_GE_DIRTY_WORLD);
 poe_ge_matrix_command(&s,POE_GE_CMD_WORLDMATRIXDATA,f24(99));
 CHECK(s.overflow_words==1);
 poe_ge_matrix_command(&s,POE_GE_CMD_WORLDMATRIXNUMBER,9);
 poe_ge_matrix_command(&s,POE_GE_CMD_WORLDMATRIXDATA,f24(10));
 CHECK(nearf(s.world.m[12],10));
 poe_ge_matrix_command(&s,POE_GE_CMD_BONEMATRIXNUMBER,12);
 for(int i=0;i<12;i++)poe_ge_matrix_command(&s,POE_GE_CMD_BONEMATRIXDATA,f24(w[i]));
 poe_gum_transform_point(&s.bones[1],p,o);
 CHECK(nearf(o[0],7)&&nearf(o[1],9)&&nearf(o[2],11));
 poe_ge_matrix_command(&s,POE_GE_CMD_BONEMATRIXNUMBER,96);
 poe_ge_matrix_command(&s,POE_GE_CMD_BONEMATRIXDATA,f24(1));
 CHECK(s.overflow_words==2);
 puts("PSP GE matrix state tests: PASS");return 0;
}
