#include "poe_ge_transform.h"
#include <math.h>
#include <string.h>
PoeGeTransformResult poe_ge_transform_vertex(const PoeGumMatrix*m,const PoeGeViewport*v,
 const float p[3],PoeGeTransformedVertex*out){
 unsigned i;float invw;
 if(!m||!v||!p||!out)return POE_GE_TRANSFORM_INVALID_ARGUMENT;
 memset(out,0,sizeof(*out));poe_gum_transform_point(m,p,out->clip);
 for(i=0;i<4;i++)if(!isfinite(out->clip[i]))return POE_GE_TRANSFORM_NONFINITE;
 if(fabsf(out->clip[3])<1.0e-8f)return POE_GE_TRANSFORM_BAD_W;
 invw=1.0f/out->clip[3];
 out->ndc[0]=out->clip[0]*invw;out->ndc[1]=out->clip[1]*invw;out->ndc[2]=out->clip[2]*invw;
 for(i=0;i<3;i++)if(!isfinite(out->ndc[i]))return POE_GE_TRANSFORM_NONFINITE;
 if(out->ndc[0]<-1.0f)out->clip_code|=1u;
 if(out->ndc[0]> 1.0f)out->clip_code|=2u;
 if(out->ndc[1]<-1.0f)out->clip_code|=4u;
 if(out->ndc[1]> 1.0f)out->clip_code|=8u;
 if(out->ndc[2]<-1.0f)out->clip_code|=16u;
 if(out->ndc[2]> 1.0f)out->clip_code|=32u;
 out->screen[0]=v->offset_x+v->scale_x*out->ndc[0];
 out->screen[1]=v->offset_y-v->scale_y*out->ndc[1];
 out->screen[2]=v->offset_z+v->scale_z*out->ndc[2];
 for(i=0;i<3;i++)if(!isfinite(out->screen[i]))return POE_GE_TRANSFORM_NONFINITE;
 return POE_GE_TRANSFORM_OK;
}
