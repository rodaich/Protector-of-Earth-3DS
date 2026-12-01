#include "poe_psp_gum.h"
#include "poe_ge_float.h"
#include <math.h>
#include <string.h>

void poe_gum_identity(PoeGumMatrix *out) {
    if (!out) return;
    memset(out,0,sizeof(*out));
    out->m[0]=out->m[5]=out->m[10]=out->m[15]=1.0f;
}
void poe_gum_multiply(PoeGumMatrix *out,const PoeGumMatrix *a,const PoeGumMatrix *b) {
    PoeGumMatrix t;
    if (!out || !a || !b) return;
    for (int col=0;col<4;col++)
        for (int row=0;row<4;row++) {
            float v=0.0f;
            for (int k=0;k<4;k++) v=poe_ge_float24_round(v+poe_ge_float24_round(a->m[k*4+row]*b->m[col*4+k]));
            t.m[col*4+row]=v;
        }
    *out=t;
}
void poe_gum_translate(PoeGumMatrix *io,float x,float y,float z) {
    PoeGumMatrix t,r;
    if (!io) return;
    poe_gum_identity(&t); t.m[12]=x;t.m[13]=y;t.m[14]=z;
    poe_gum_multiply(&r,io,&t);*io=r;
}
void poe_gum_scale(PoeGumMatrix *io,float x,float y,float z) {
    PoeGumMatrix t,r;
    if (!io) return;
    poe_gum_identity(&t);t.m[0]=x;t.m[5]=y;t.m[10]=z;
    poe_gum_multiply(&r,io,&t);*io=r;
}
int poe_gum_rotate(PoeGumMatrix *io,float radians,float x,float y,float z) {
    PoeGumMatrix t,r;
    float len=sqrtf(x*x+y*y+z*z);
    if (!io || !isfinite(len) || len<1.0e-8f || !isfinite(radians)) return 0;
    x/=len;y/=len;z/=len;
    float c=cosf(radians),s=sinf(radians),q=1.0f-c;
    poe_gum_identity(&t);
    t.m[0]=x*x*q+c;   t.m[4]=x*y*q-z*s; t.m[8]=x*z*q+y*s;
    t.m[1]=y*x*q+z*s; t.m[5]=y*y*q+c;   t.m[9]=y*z*q-x*s;
    t.m[2]=z*x*q-y*s; t.m[6]=z*y*q+x*s; t.m[10]=z*z*q+c;
    poe_gum_multiply(&r,io,&t);*io=r;return 1;
}
int poe_gum_perspective(PoeGumMatrix *out,float fovy,float aspect,float near_z,float far_z) {
    if (!out || !isfinite(fovy) || !isfinite(aspect) || !isfinite(near_z) || !isfinite(far_z) ||
        fovy<=0.0f || fovy>=3.14159265f || aspect<=0.0f || near_z<=0.0f || far_z<=near_z) return 0;
    float f=1.0f/tanf(fovy*0.5f);
    memset(out,0,sizeof(*out));
    out->m[0]=f/aspect;out->m[5]=f;
    out->m[10]=(far_z+near_z)/(near_z-far_z);
    out->m[11]=-1.0f;
    out->m[14]=(2.0f*far_z*near_z)/(near_z-far_z);
    return 1;
}
void poe_gum_transform_point(const PoeGumMatrix *m,const float in[3],float out[4]) {
    if (!m || !in || !out) return;
    float v[4]={in[0],in[1],in[2],1.0f};
    for (int row=0;row<4;row++)
        {float acc=0.0f;for(int col=0;col<4;col++)acc=poe_ge_float24_round(acc+poe_ge_float24_round(m->m[col*4+row]*v[col]));out[row]=acc;}
}
