#include "poe_anim.h"
#include <math.h>
#include <stdio.h>
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);return 1;} } while(0)
static int near(float a,float b){return fabsf(a-b)<1.0e-4f;}
static PoeAnimTRS trs(float x,float y,float z) {
    PoeAnimTRS t={{x,y,z},{0,0,0,1},{1,1,1}};return t;
}
int main(void) {
    float identity[16];poe_anim_identity(identity);
    PoeAnimBone bones[2]={
        {-1,{{0,0,0},{0,0,0,1},{1,1,1}},
            {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}},
        {0,{{0,1,0},{0,0,0,1},{1,1,1}},
            {1,0,0,0,0,1,0,0,0,0,1,0,0,-1,0,1}}
    };
    PoeAnimKey keys[2]={{0,{{0,0,0},{0,0,0,1},{1,1,1}}},
                        {1,{{2,0,0},{0,0,0,1},{1,1,1}}}};
    PoeAnimTrack tracks[1]={{0,2,keys}};
    PoeAnimSkeleton skeleton={2,bones};
    PoeAnimClip clip={1.0f,1,0,tracks};
    float matrices[32];
    CHECK(poe_anim_validate(&skeleton,&clip));
    CHECK(poe_anim_build_skin_matrices(&skeleton,&clip,0.5f,matrices,2));
    CHECK(near(matrices[12],1.0f));
    CHECK(near(matrices[16+12],1.0f));
    CHECK(near(matrices[16+13],0.0f));
    clip.loop=1;
    CHECK(poe_anim_build_skin_matrices(&skeleton,&clip,1.5f,matrices,2));
    CHECK(near(matrices[12],1.0f));
    CHECK(!poe_anim_build_skin_matrices(&skeleton,&clip,0.5f,matrices,1));
    bones[1].parent=1;
    CHECK(!poe_anim_validate(&skeleton,&clip));
    (void)identity;
    puts("PSP animation/skeleton core tests: PASS");
    return 0;
}
