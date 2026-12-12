#include <assert.h>
#include <stdlib.h>
#include <string.h>
#define psp_scanout psp_scanout_reference
#include "../runtime/ben10/psp_scanout.h"
#undef psp_scanout
#undef PSP_SCANOUT_H
#define PSP_GE_V18 1
#include "../runtime/ben10/psp_scanout.h"
int main(void){
    unsigned char *src=malloc(512u*272u*4u),*a=malloc(400u*240u*3u),*b=malloc(400u*240u*3u);
    assert(src && a && b);
    for(unsigned i=0;i<512u*272u*4u;++i) src[i]=(unsigned char)(i*73u+(i>>8));
    for(unsigned f=0;f<4;++f){
        assert(psp_scanout_reference(src,512u*272u*4u,512,f,a,400u*240u*3u));
        assert(psp_scanout(src,512u*272u*4u,512,f,b,400u*240u*3u));
        assert(!memcmp(a,b,400u*240u*3u));
    }
    free(src);free(a);free(b);
}
