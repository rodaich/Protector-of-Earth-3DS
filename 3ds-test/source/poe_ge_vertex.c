#include "poe_ge_vertex.h"
#include <limits.h>
#include <math.h>
#include <string.h>

static size_t scalar_size(uint8_t type) { return type==1u?1u:(type==2u?2u:(type==3u?4u:0u)); }
static int add_size(size_t *v,size_t n) { if(n>SIZE_MAX-*v)return 0;*v+=n;return 1; }
static uint16_t rd16(const uint8_t*p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static uint32_t rd32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static float component(const uint8_t*p,uint8_t type){
 if(type==1u)return (float)(int8_t)p[0];
 if(type==2u)return (float)(int16_t)rd16(p);
 { union {uint32_t u;float f;} v;v.u=rd32(p);return v.f; }
}
static float weight_component(const uint8_t*p,uint8_t type){
 if(type==1u)return (float)p[0]/128.0f;
 if(type==2u)return (float)rd16(p)/32768.0f;
 {union{uint32_t u;float f;}v;v.u=rd32(p);return v.f;}
}
static void decode_vec(const uint8_t*p,uint8_t type,unsigned n,float*out){
 size_t s=scalar_size(type);unsigned i;for(i=0;i<n;i++)out[i]=component(p+i*s,type);
}
static uint8_t expand5(unsigned v){return (uint8_t)((v<<3)|(v>>2));}
static uint8_t expand6(unsigned v){return (uint8_t)((v<<2)|(v>>4));}
static uint8_t expand4(unsigned v){return (uint8_t)((v<<4)|v);}

PoeGeVertexResult poe_ge_vertex_layout(uint32_t vtype,PoeGeVertexLayout*out){
 PoeGeVertexLayout l;size_t n=0,s;
 if(!out)return POE_GE_VERTEX_INVALID_ARGUMENT;
 memset(&l,0,sizeof(l));l.vtype=vtype;
 l.texcoord_type=(uint8_t)(vtype&3u);l.color_type=(uint8_t)((vtype>>2)&7u);
 l.normal_type=(uint8_t)((vtype>>5)&3u);l.position_type=(uint8_t)((vtype>>7)&3u);
 l.weight_type=(uint8_t)((vtype>>9)&3u);l.index_type=(uint8_t)((vtype>>11)&3u);l.weight_count=(uint8_t)(((vtype>>14)&7u)+1u);l.morph_count=(uint8_t)(((vtype>>18)&7u)+1u);
 if(l.position_type==0u || !scalar_size(l.position_type) ||
    (l.texcoord_type && !scalar_size(l.texcoord_type)) ||
    (l.normal_type && !scalar_size(l.normal_type)) ||
    (l.weight_type && !scalar_size(l.weight_type)))return POE_GE_VERTEX_UNSUPPORTED_FORMAT;
 if(l.color_type!=0u && (l.color_type<4u || l.color_type>7u))return POE_GE_VERTEX_UNSUPPORTED_FORMAT;
 if(l.index_type==3u)return POE_GE_VERTEX_UNSUPPORTED_FORMAT;
 l.weight_offset=n;if(l.weight_type){s=scalar_size(l.weight_type);if(!add_size(&n,s*l.weight_count))return POE_GE_VERTEX_UNSUPPORTED_FORMAT;}
 l.texcoord_offset=n;if(l.texcoord_type&&!add_size(&n,scalar_size(l.texcoord_type)*2u))return POE_GE_VERTEX_UNSUPPORTED_FORMAT;
 l.color_offset=n;if(l.color_type&&!add_size(&n,l.color_type==7u?4u:2u))return POE_GE_VERTEX_UNSUPPORTED_FORMAT;
 l.normal_offset=n;if(l.normal_type&&!add_size(&n,scalar_size(l.normal_type)*3u))return POE_GE_VERTEX_UNSUPPORTED_FORMAT;
 l.position_offset=n;if(!add_size(&n,scalar_size(l.position_type)*3u))return POE_GE_VERTEX_UNSUPPORTED_FORMAT;
 l.target_stride=n;if(l.morph_count>SIZE_MAX/n)return POE_GE_VERTEX_UNSUPPORTED_FORMAT;l.stride=n*l.morph_count;*out=l;return POE_GE_VERTEX_OK;
}


PoeGeVertexResult poe_ge_decode_weights(const PoeGeVertexLayout*l,const uint8_t*data,size_t size,
 size_t index,float*out,size_t capacity){
 size_t offset,i,s;
 if(!l||(!data&&l->weight_type)||(!out&&l->weight_type))return POE_GE_VERTEX_INVALID_ARGUMENT;
 if(!l->weight_type)return POE_GE_VERTEX_OK;
 if(l->stride==0u||capacity<l->weight_count||index>SIZE_MAX/l->stride)return POE_GE_VERTEX_INVALID_ARGUMENT;
 offset=index*l->stride;
 if(offset>size||l->stride>size-offset)return POE_GE_VERTEX_OUT_OF_BOUNDS;
 s=scalar_size(l->weight_type);
 for(i=0;i<l->weight_count;i++)out[i]=weight_component(data+offset+l->weight_offset+i*s,l->weight_type);
 return POE_GE_VERTEX_OK;
}

PoeGeVertexResult poe_ge_decode_indices(const PoeGeVertexLayout*l,const uint8_t*data,size_t size,
 size_t count,uint32_t vertices,uint16_t*out){
 size_t i,bytes;
 if(!l||!out||(!data&&l->index_type!=0u))return POE_GE_VERTEX_INVALID_ARGUMENT;
 if(l->index_type==0u){if(count>vertices||count>65536u)return POE_GE_VERTEX_OUT_OF_BOUNDS;for(i=0;i<count;i++)out[i]=(uint16_t)i;return POE_GE_VERTEX_OK;}
 bytes=l->index_type==1u?1u:2u;
 if(count>SIZE_MAX/bytes||count*bytes>size)return POE_GE_VERTEX_OUT_OF_BOUNDS;
 for(i=0;i<count;i++){
  uint32_t index=l->index_type==1u?data[i]:(uint32_t)rd16(data+i*2u);
  if(index>=vertices)return POE_GE_VERTEX_OUT_OF_BOUNDS;
 }
 for(i=0;i<count;i++)out[i]=l->index_type==1u?(uint16_t)data[i]:rd16(data+i*2u);
 return POE_GE_VERTEX_OK;
}

PoeGeVertexResult poe_ge_decode_vertex(const PoeGeVertexLayout*l,const uint8_t*data,size_t size,size_t index,
 PoeGeTexcoord*uv,PoeGeColor*rgba,PoeGeVec3*normal,PoeGeVec3*position){
 size_t offset;float v[3];
 if(!l||!data||l->stride==0u||!position)return POE_GE_VERTEX_INVALID_ARGUMENT;
 if(index>(SIZE_MAX/l->stride))return POE_GE_VERTEX_OUT_OF_BOUNDS;
 offset=index*l->stride;if(offset>size||l->stride>size-offset)return POE_GE_VERTEX_OUT_OF_BOUNDS;
 if(uv&&l->texcoord_type){decode_vec(data+offset+l->texcoord_offset,l->texcoord_type,2,v);uv->u=v[0];uv->v=v[1];}
 if(rgba&&l->color_type){
  const uint8_t*p=data+offset+l->color_offset;unsigned x;
  if(l->color_type==7u){rgba->r=p[0];rgba->g=p[1];rgba->b=p[2];rgba->a=p[3];}
  else{x=rd16(p);if(l->color_type==4u){rgba->r=expand5((x>>0)&31u);rgba->g=expand6((x>>5)&63u);rgba->b=expand5((x>>11)&31u);rgba->a=255u;}
   else if(l->color_type==5u){rgba->r=expand5(x&31u);rgba->g=expand5((x>>5)&31u);rgba->b=expand5((x>>10)&31u);rgba->a=(x&0x8000u)?255u:0u;}
   else{rgba->r=expand4(x&15u);rgba->g=expand4((x>>4)&15u);rgba->b=expand4((x>>8)&15u);rgba->a=expand4((x>>12)&15u);}}
 }
 if(normal&&l->normal_type){decode_vec(data+offset+l->normal_offset,l->normal_type,3,v);normal->x=v[0];normal->y=v[1];normal->z=v[2];}
 decode_vec(data+offset+l->position_offset,l->position_type,3,v);position->x=v[0];position->y=v[1];position->z=v[2];
 return POE_GE_VERTEX_OK;
}

PoeGeVertexResult poe_ge_decode_morph_vertex(const PoeGeVertexLayout*l,const uint8_t*d,size_t size,size_t index,const float weights[8],PoeGeTexcoord*uv,PoeGeColor*color,PoeGeVec3*normal,PoeGeVec3*position,float*out_weights,size_t cap){
 PoeGeVertexLayout one;size_t base,t;double su=0,sv=0,px=0,py=0,pz=0,nx=0,ny=0,nz=0,cr=0,cg=0,cb=0,ca=0,bw[8]={0};float tw[8];unsigned b;
 if(!l||!d||!weights||!position||!l->target_stride||!l->morph_count||l->morph_count>8u)return POE_GE_VERTEX_INVALID_ARGUMENT;
 if(index>SIZE_MAX/l->stride)return POE_GE_VERTEX_OUT_OF_BOUNDS;
 base=index*l->stride;if(base>size||l->stride>size-base)return POE_GE_VERTEX_OUT_OF_BOUNDS;
 one=*l;one.stride=l->target_stride;one.morph_count=1;
 if(l->weight_type&&(!out_weights||cap<l->weight_count))return POE_GE_VERTEX_INVALID_ARGUMENT;
 for(t=0;t<l->morph_count;t++){
  PoeGeTexcoord tuv={0,0};PoeGeColor tc={255,255,255,255};PoeGeVec3 tn={0,0,0},tp={0,0,0};size_t off=base+t*l->target_stride;
  if(!isfinite(weights[t]))return POE_GE_VERTEX_INVALID_ARGUMENT;
  if(poe_ge_decode_vertex(&one,d+off,l->target_stride,0,&tuv,&tc,&tn,&tp)!=POE_GE_VERTEX_OK)return POE_GE_VERTEX_OUT_OF_BOUNDS;
  if(l->weight_type){if(poe_ge_decode_weights(&one,d+off,l->target_stride,0,tw,8)!=POE_GE_VERTEX_OK)return POE_GE_VERTEX_OUT_OF_BOUNDS;for(b=0;b<l->weight_count;b++){if(!isfinite(tw[b]))return POE_GE_VERTEX_INVALID_ARGUMENT;bw[b]+=(double)tw[b]*weights[t];}}
  su+=(double)tuv.u*weights[t];sv+=(double)tuv.v*weights[t];px+=(double)tp.x*weights[t];py+=(double)tp.y*weights[t];pz+=(double)tp.z*weights[t];
  nx+=(double)tn.x*weights[t];ny+=(double)tn.y*weights[t];nz+=(double)tn.z*weights[t];
  cr+=(double)tc.r*weights[t];cg+=(double)tc.g*weights[t];cb+=(double)tc.b*weights[t];ca+=(double)tc.a*weights[t];
 }
 if(!isfinite(px)||!isfinite(py)||!isfinite(pz)||!isfinite(su)||!isfinite(sv))return POE_GE_VERTEX_INVALID_ARGUMENT;
 if(uv){uv->u=(float)su;uv->v=(float)sv;}position->x=(float)px;position->y=(float)py;position->z=(float)pz;
 if(normal){normal->x=(float)nx;normal->y=(float)ny;normal->z=(float)nz;}
 if(color){double vals[4]={cr,cg,cb,ca};uint8_t*out=(uint8_t*)color;for(b=0;b<4;b++){double q=vals[b];if(q<0)q=0;if(q>255)q=255;out[b]=(uint8_t)(q+0.5);}}
 if(l->weight_type)for(b=0;b<l->weight_count;b++)out_weights[b]=(float)bw[b];
 return POE_GE_VERTEX_OK;
}
