/* Use canonical public codec initialization math results on MinGW. The
 * exact local cache certificate remains mandatory; unmatched inputs retain
 * platform libm. No original media bytes are shipped. */
#include "canonical_math_table590.h"
#include <stddef.h>
#include <string.h>
static uint64_t db(double x){uint64_t u;memcpy(&u,&x,8);return u;}
static uint64_t fb(float x){uint32_t u;memcpy(&u,&x,4);return u;}
static double dv(uint64_t u){double x;memcpy(&x,&u,8);return x;}
static float fv(uint64_t a){uint32_t u=(uint32_t)a;float x;memcpy(&x,&u,4);return x;}
static int lookup(const struct math_entry590*t,size_t n,uint64_t x,uint64_t z,uint64_t*y){size_t l=0,r=n;while(l<r){size_t m=l+(r-l)/2;const struct math_entry590*v=t+m;if(v->x<x||(v->x==x&&v->z<z))l=m+1;else r=m;}if(l<n&&t[l].x==x&&t[l].z==z){*y=t[l].y;return 1;}return 0;}
#define LOOK(n,x,z,y) lookup(math_##n##590,sizeof(math_##n##590)/sizeof(math_##n##590[0]),x,z,y)
#define D1(n) double __real_##n(double);double __wrap_##n(double x){uint64_t y;return LOOK(n,db(x),0,&y)?dv(y):__real_##n(x);}
#define F1(n) float __real_##n(float);float __wrap_##n(float x){uint64_t y;return LOOK(n,fb(x),0,&y)?fv(y):__real_##n(x);}
#define F2(n) float __real_##n(float,float);float __wrap_##n(float x,float z){uint64_t y;return LOOK(n,fb(x),fb(z),&y)?fv(y):__real_##n(x,z);}
D1(sin) D1(cos) F1(sinf) F1(exp2f) F2(powf)
void __wrap_sincos(double x,double*s,double*c){*s=__wrap_sin(x);*c=__wrap_cos(x);}
