#include "poe_ge_vertex.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
int main(void){
 PoeGeVertexLayout l;PoeGeVec3 p,n;PoeGeTexcoord uv;PoeGeColor c;uint16_t indices[4];
 uint32_t vt=3u|(7u<<2)|(3u<<5)|(3u<<7);uint8_t v[36];memset(v,0,sizeof(v));
 assert(poe_ge_vertex_layout(vt,&l)==POE_GE_VERTEX_OK);assert(l.stride==36);
 {float values[2]={0.25f,0.75f};memcpy(v,values,sizeof(values));}
 v[8]=10;v[9]=20;v[10]=30;v[11]=40;
 {float values[6]={0,0,1,11,12,13};memcpy(v+12,values,sizeof(values));}
 assert(poe_ge_decode_vertex(&l,v,sizeof(v),0,&uv,&c,&n,&p)==POE_GE_VERTEX_OK);
 assert(uv.u>0.24f&&uv.u<0.26f&&uv.v>0.74f&&uv.v<0.76f);
 assert(c.r==10&&c.g==20&&c.b==30&&c.a==40);assert(n.z==1.0f);assert(p.x==11&&p.y==12&&p.z==13);
 assert(poe_ge_decode_vertex(&l,v,sizeof(v),1,&uv,&c,&n,&p)==POE_GE_VERTEX_OUT_OF_BOUNDS);
 assert(poe_ge_decode_indices(&l,0,0,3,3,indices)==POE_GE_VERTEX_OK);assert(indices[0]==0&&indices[2]==2);
 {uint8_t idx8[3]={2,0,1};assert(poe_ge_vertex_layout(vt|(1u<<11),&l)==POE_GE_VERTEX_OK);assert(l.index_type==1);assert(poe_ge_decode_indices(&l,idx8,sizeof(idx8),3,3,indices)==POE_GE_VERTEX_OK);assert(indices[0]==2&&indices[1]==0&&indices[2]==1);idx8[2]=3;assert(poe_ge_decode_indices(&l,idx8,sizeof(idx8),3,3,indices)==POE_GE_VERTEX_OUT_OF_BOUNDS);}
 {uint8_t idx16[6]={1,0,0,0,2,0};assert(poe_ge_vertex_layout(vt|(2u<<11),&l)==POE_GE_VERTEX_OK);assert(poe_ge_decode_indices(&l,idx16,sizeof(idx16),3,3,indices)==POE_GE_VERTEX_OK);assert(indices[0]==1&&indices[1]==0&&indices[2]==2);}
 {float weights[2];uint8_t skinned[14]={64,192};float pos[3]={1,2,3};memcpy(skinned+2,pos,sizeof(pos));assert(poe_ge_vertex_layout((3u<<7)|(1u<<9)|(1u<<14),&l)==POE_GE_VERTEX_OK);assert(l.weight_count==2&&l.stride==14);assert(poe_ge_decode_weights(&l,skinned,sizeof(skinned),0,weights,2)==POE_GE_VERTEX_OK);assert(weights[0]==0.5f&&weights[1]==1.5f);assert(poe_ge_decode_weights(&l,skinned,sizeof(skinned),0,weights,1)==POE_GE_VERTEX_INVALID_ARGUMENT);}
 {
  uint32_t mv=(3u<<7)|(1u<<18);uint8_t md[24];const float tv[6]={1,2,3,5,6,7};const float mw[8]={0.25f,0.75f,0,0,0,0,0,0};PoeGeVec3 mp;PoeGeTexcoord uv2;PoeGeColor col2;float weights2[8];
  memcpy(md,tv,sizeof(tv));assert(poe_ge_vertex_layout(mv,&l)==POE_GE_VERTEX_OK);assert(l.morph_count==2&&l.target_stride==12&&l.stride==24);
  assert(poe_ge_decode_morph_vertex(&l,md,sizeof(md),0,mw,&uv2,&col2,&n,&mp,weights2,8)==POE_GE_VERTEX_OK);
  assert(mp.x>3.99f&&mp.x<4.01f&&mp.y>4.99f&&mp.y<5.01f&&mp.z>5.99f&&mp.z<6.01f);
 }
 assert(poe_ge_vertex_layout(vt|(3u<<11),&l)==POE_GE_VERTEX_UNSUPPORTED_FORMAT);
 assert(poe_ge_vertex_layout(0,&l)==POE_GE_VERTEX_UNSUPPORTED_FORMAT);
 assert(poe_ge_vertex_layout(3u|(1u<<7),&l)==POE_GE_VERTEX_OK);
 return 0;
}
