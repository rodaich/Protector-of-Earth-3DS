#include "poe_ge_morph.h"
#include <math.h>
#include <stdint.h>
int poe_ge_morph_blend(const float*t,size_t count,size_t components,const float*w,float*out){
 size_t i,j;if(!t||!w||!out||count==0||count>8||components==0||components>4)return 0;
 for(i=0;i<count;i++)if(!isfinite(w[i]))return 0;
 for(j=0;j<components;j++){double sum=0.0;for(i=0;i<count;i++){float v=t[i*components+j];if(!isfinite(v))return 0;sum+=(double)v*(double)w[i];}if(!isfinite(sum)||sum>3.4028234e38||sum< -3.4028234e38)return 0;out[j]=(float)sum;}
 return 1;
}
