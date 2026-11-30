#include "poe_psp_gum.h"
#include <math.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while(0)
static int near(float a,float b){return fabsf(a-b)<1.0e-5f;}
int main(void){
    PoeGumMatrix m;
    float p[3]={1.0f,2.0f,3.0f},o[4];
    poe_gum_identity(&m);
    poe_gum_translate(&m,4.0f,-1.0f,2.0f);
    poe_gum_transform_point(&m,p,o);
    CHECK(near(o[0],5.0f)&&near(o[1],1.0f)&&near(o[2],5.0f)&&near(o[3],1.0f));
    poe_gum_identity(&m);
    poe_gum_scale(&m,2.0f,3.0f,4.0f);
    poe_gum_transform_point(&m,p,o);
    CHECK(near(o[0],2.0f)&&near(o[1],6.0f)&&near(o[2],12.0f));
    poe_gum_identity(&m);
    CHECK(poe_gum_rotate(&m,1.57079632679f,0.0f,0.0f,1.0f));
    poe_gum_transform_point(&m,(float[3]){1.0f,0.0f,0.0f},o);
    CHECK(near(o[0],0.0f)&&near(o[1],1.0f));
    CHECK(!poe_gum_rotate(&m,1.0f,0.0f,0.0f,0.0f));
    CHECK(poe_gum_perspective(&m,1.0471975512f,4.0f/3.0f,0.1f,100.0f));
    CHECK(m.m[0]>0.0f&&m.m[5]>0.0f&&near(m.m[11],-1.0f));
    CHECK(!poe_gum_perspective(&m,0.0f,1.0f,0.1f,100.0f));
    puts("PSP GUM compatibility tests: PASS");
    return 0;
}
