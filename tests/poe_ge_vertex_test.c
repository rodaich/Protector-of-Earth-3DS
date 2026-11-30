#include "poe_ge_vertex.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
int main(void){
 PoeGeVertexLayout l;PoeGeVec3 p,n;PoeGeTexcoord uv;PoeGeColor c;
 /* VTYPE: float UV, RGBA8888, float normal, float position */
 uint32_t vt=3u|(7u<<2)|(3u<<5)|(3u<<7);
 uint8_t v[48];memset(v,0,sizeof(v));
 assert(poe_ge_vertex_layout(vt,&l)==POE_GE_VERTEX_OK);assert(l.stride==48);
 {float values[8]={0.25f,0.75f,0,0,1,2,3,4};memcpy(v,values,sizeof(values));}
 v[8]=10;v[9]=20;v[10]=30;v[11]=40;
 {float values[6]={0,0,1,11,12,13};memcpy(v+12,values,sizeof(values));}
 assert(poe_ge_decode_vertex(&l,v,sizeof(v),0,&uv,&c,&n,&p)==POE_GE_VERTEX_OK);
 assert(uv.u>0.24f&&uv.u<0.26f&&uv.v>0.74f&&uv.v<0.76f);
 assert(c.r==10&&c.g==20&&c.b==30&&c.a==40);assert(n.z==1.0f);assert(p.x==11&&p.y==12&&p.z==13);
 assert(poe_ge_decode_vertex(&l,v,sizeof(v),1,&uv,&c,&n,&p)==POE_GE_VERTEX_OUT_OF_BOUNDS);
 assert(poe_ge_vertex_layout(0,&l)==POE_GE_VERTEX_UNSUPPORTED_FORMAT);
 assert(poe_ge_vertex_layout(3u|(1u<<7),&l)==POE_GE_VERTEX_OK);
 return 0;
}
